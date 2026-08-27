# Bitplane DMA — Design Document (R0410, Gate 1, revision 3)

**Status:** design for ADR-0026 revision 4 (THREE Gate 2 FAILs,
then PASS WITH CONDITIONS at the fourth attempt; all conditions
applied, execution shown). Ground truth: F-BP1…F-BP13 +
SRC-1 (the inverted fetch/sprite discrepancy).

## 1. State (all scalars, chipset-owned, memcmp-safe)

| field | type | reset (explicit line in `am_chipset_reset`, every field) | note |
|---|---|---|---|
| `bplcon0` | uint16 | 0 — LPEN/LACE/ERSY zero SOURCED ("reset on power up", node0022); rest convention | engine consumes HIRES(15), BPU(14-12) |
| `bpl_pt[6]` | uint32 | 0 | bits 18:1 live, bit 0 forced 0, **masked after EVERY update** |
| `bpl1mod`, `bpl2mod` | int16 | 0 | per F-BP10 |
| `ddfstrt`, `ddfstop` | uint16 | 0 | consumed through mask AND clamp (§4) |
| `diwstrt`, `diwstop` | uint16 | 0 | vertical halves consumed; horizontal stored for Denise |
| `bpl_dat[6]` | uint16 | 0 | landing latches; CPU-writable (sourced) |
| `bpl_fetched` | uint8 | 0 | fetch ran since the last modulo add |
| `bpl_claimed` | uint8 | 0 | THIS CCK's claim — the single spelling (§5) |

## 2. Register decode delta ($DFF000 word clause)

The 25 new selects join `am_chipset_custom_write` as the
**direct-register class** (review condition 12 — "plain-write"
under-described it: BPLCON0/DDF/DIW/DAT/mods store or sign-load;
**the twelve pointer halves COMPOSE**: PTH → bits 18:16, PTL → bits
15:1, bit 0 forced). The SET/CLR protocol and its derive-at-tail
remain the three interrupt-family registers' own; direct-register
cases return before the tail. The AHRM's own long-word pointer idiom
(node0077: the pointer "written as a long word") decomposes into
PTH-then-PTL through the EXISTING two-word path (`am_memory.c`'s
R0407 note) — stated, no new mechanism.

## 3. The fetch engine (inside `am_chipset_tick`, storage threaded)

Per CCK, cheapest first:
1. `(dmacon & (DMAEN|BPLEN)) == (DMAEN|BPLEN)`.
2. `bpu = (bplcon0 >> 12) & 7; if (bpu == 0 || bpu == 7) no fetch`
   (CC-14's explicit gate).
3. Vertical: `VSTART <= vpos < VSTOP` (complement rule).
4. Horizontal: hpos inside the clamped-masked window per §4's unit
   rule (computed from the registers AS THEY ARE THIS CCK).
5. Cell: `cell = (hpos - start) % unit`; plane = lores
   `[-,4,6,2,-,3,5,1][cell&7]` / hires `[4,2,3,1][cell&3]`; fetch
   iff `plane != 0 && plane <= bpu`.
On fetch: storage read at `bpl_pt[p-1]` → `bpl_dat[p-1]`; pointer
`+2` then masked to bits 18:1; set `bpl_fetched`; set `bpl_claimed`.
**The modulo boundary, defined per-CCK (attempt-2 condition 4,
edges settled at attempt 3):** at each CCK where `bpl_fetched` is
set AND the window is NOT active at this hpos under the CURRENT
register values (normal case: the first CCK past the last unit —
F-BP11's DDFSTOP-defined end; a mid-line DDF/HIRES write that moves
the edge behind hpos fires it at the very next CCK), add the modulo
to **the planes the ACTIVE PATTERN gives a cell AND number ≤ BPU**
(mode-aware — attempt-3 condition 3: hires has no cell for planes
5-6; **CC-16** covers hires BPU=5/6 as planes-1-4-only), each add
re-masked, clear `bpl_fetched`. **The boundary is evaluated
INDEPENDENTLY of the enable gate** (enables gate fetching; the
boundary is window geometry — a mid-line disable does not suppress a
pending add), and under mid-line rewrites it **may fire more than
once per line** — deterministic, and BPLxPT reflects every add.
**Backstop:** the line-wrap add is DEFENSIVE AND UNREACHABLE —
the $D8 clamp ends every window by $DB (hires, 4-CCK unit) or $DF
(lores, 8-CCK unit), both short of the 227/228-CCK line (the proof,
both modes — the fourth attempt corrected the hires-only bound) —
kept as defence, named as such.
NULL storage: no fetch (bench posture). **Overlay-blindness, in
full (attempt-3 condition 10 — no deferral to an overwritten
revision):** the storage sextet never consults the ROM overlay
(U10) — correct BY DESIGN for a DMA participant: OVL is a
processor-address-space decode property; Agnus fetches physical chip
RAM. **Re-entrancy, in full:** `am_memory_storage_read16` is const
on `am_memory_t`, touches `initialized` and `chip[]` only, and
ADR-0015 D2's ordering (validation before the first bus cycle; grant
before transfer) means a nested fetch can never observe a partial
accessor — structural, not convenient (the R0406 style).

## 4. The DDF→CCK mapping (re-derived; review condition 1)

- **Mask is hardware** (F-BP8): lores `& 0xF8`, hires `& 0xFC`.
- **Clamp is hardware** (F-BP9): `start = max(start,$18)`,
  `stop = min(stop,$D8)` — and the clamp is what bounds the bus's
  denial loop (hpos 0..$17's twelve even slots are always free).
- **Units are 8 CCK lores / 4 CCK hires** — the rule that survives
  every case (rev 2's 8-CCK-blocks-in-both failed spans ≡ 4 mod 8):
  units anchored at the masked-and-clamped start; **the last unit is
  the one starting at `stop`, PLUS — in hires only — one further
  unit, suppressed when it would start past the $D8 clamp.** This
  explains F-BP9's "only one word is fetched at this limit"
  MECHANICALLY (the pair's second unit would start at $DC) instead
  of as a named exception, and it is derived from F-BP2's own lead
  asymmetry: display start minus DDFSTRT = **8.5 clocks lores / 4.5
  hires = one unit plus half a clock in each mode** — direct
  evidence for the 4-CCK hires unit AND for the anchor (any other
  phase breaks the relation; the strongest corroboration, stronger
  than the `+`/`*` marks, which corroborate parity).
- **The even-anchor property, stated (attempt-2 condition 13):**
  mask and clamp both produce EVEN values, so cell parity == hpos
  parity — the entire theft model rests on this, by construction.
  **And the no-truncation property (attempt-3's NF-16):** $F8/$FC
  make start and stop unit-multiples and both clamp bounds are
  multiples of 8, so (stop − start) is ALWAYS an exact multiple of
  the unit — "the last unit is the one starting at stop" never has
  a truncation case. F-BP2's own "programming resolution of 16
  pixels (8 clocks in low resolution mode, 4 clocks in high
  resolution mode)" is the direct statement of the unit lengths,
  cited beside the lead-asymmetry derivation.
- **The arithmetic, shown against SEVEN cases:**

| case | source figure | rule gives |
|---|---|---|
| lores $38/$D0 | 20 | units $38..$D0 = 20 ✓ |
| hires $3C/$D4 | 40 | 4-CCK units $3C..$D4 = 39, +1 further unit at $D8 (≤ clamp) = **40** ✓ |
| lores $18/$D8 | 25 | 25 ✓ |
| hires $18/$D8 | 49 | units $18..$D8 = 49, the +1 unit at $DC SUPPRESSED (past clamp) = **49** ✓ — F-BP9's "one word at this limit", mechanical |
| lores $30/$D0 | 21 | 21 ✓ |
| hires $3C/$D0 | 39 (F-BP2's relation) | units $3C..$D0 = 38, +1 at $D4 = **39** ✓ |
| hires scroll $38/$D4 | 41 (F-BP2 + F-BP13) | units $38..$D4 = 40, +1 at $D8 = **41** ✓ |

  (Lores words per line = unit count; hires words per plane per line
  = unit count, one word per 4-CCK unit.)

## 5. The arbiter consultation — SINGLE-SPELLED (review condition 5)

The tick, having decided this CCK (§3), records the decision in
`bpl_claimed` (a chipset scalar, set/cleared every CCK). The header
inline `am_chipset_bitplane_claims(chipset)` **reads the fact** —
it recomputes nothing (the R0396 one-spelling lesson,
`am_chipset.h:317-329`, applied in advance). Ordering verified: the
tick for CCK N runs when N is entered (`enter_one_cck`), before any
eligibility test AT N — the arbiter consults a recorded fact, never
a prediction, and a same-CCK register write cannot desynchronize
them. `cpu_slot_is_eligible` consults it for even slots only. Cost:
one scalar read in the denial loop; the mask test lives in the tick
where it always was.
**Trace:** theft denials land in `uint16_t steal_wait`, which
**consumes the record's entire remaining reserved half** (review
condition 6 — rev 2's "remainder asserted zero" was false: R0408
left exactly one uint16). 24 bytes hold (8+4+2+2+1+1+1+1+2+2);
`test_bus_trace.c:46`'s `r.reserved` assertion CHANGES (named — the
ADR's no-test-semantics-move claim is scoped to the threading only);
the record-contract change is declared in the Amends block.

## 6. The threaded storage path

All four public entry points gain `struct am_memory *storage`:
`am_bus_cpu_cycle(bus, address, is_write, width, cls, storage)` —
**the real signature order** (review condition 11) —
`am_bus_elapse(bus, cck, storage)`, `am_bus_settle(bus, storage)`,
`am_bus_instruction_boundary(bus, published_n, storage)`;
`enter_one_cck(bus, storage)` → `am_chipset_tick(chipset, timing,
storage)`. **The forward-declaration property (fourth attempt,
condition 4):** `am_chipset.h` gains `struct am_memory;` as a
forward declaration and NEVER includes `am_memory.h` — the ADR-0015
E3 shape that keeps the type-level acyclicity true. **Naming note
(attempt-3 condition 11):** `am_bus.h`
already uses a function-scoped parameter named `storage` in
`am_bus_trace_attach` (the trace record array) — a homonym, not a
collision (parameter names are function-scoped); noted so Gate 3
does not "fix" it into inconsistency. **`am_machine.c` has EIGHT call sites** (review condition
2): settle ×4 (303/362/442/464), boundary ×3 (168/322/477), **and
`am_bus_elapse(&machine->bus, 1u)` at line 340 — the STOPPED-CPU
clause**: left NULL, bitplane DMA would go dark for the whole of
every STOP, a guest-code-correlated hole; it passes
`&machine->memory` like the rest. Memory's accessors pass
themselves; tests pass their memory or NULL. **ADR-0015 D5(iii)
discharged in place** (fourth attempt, condition 8 — no deferral to
an overwritten revision): "charge the boundary remainder … through
the same catch-up loop (idle CCKs tick Timing and participants; no
arbiter test)" — the threading makes every boundary remainder tick
the fetch engine, the clause's own demand. **Alternative E3's
adopted provision consumed**: "chipset participants … receive
storage access by parameter and use the storage sextet, which cannot
re-enter the bus" — this release is that provision's first consumer.

## 7. Acceptance suites (Gate 3 shape — IN FULL, review condition 9)

New `tests/machine/test_bitplane_dma.c`, ten groups:
1. Slot map lores, BPU=1..4: only odd cells fetch (plane order
   4,2,3,1 proven via distinct data); CPU even-slot accesses inside
   the window UNDELAYED.
2. The theft, BPU=5,6: even cells 2/6 claim; a CPU chip-RAM access
   at a stolen slot waits; `steal_wait` records it, `waits` stays
   mis-phase-only (the discrimination asserted).
3. Hires lockout at BPU=4: every cell claimed for the window's
   span; BPU=1..2 steal NOTHING (odd cells only); **BPU=3 steals
   HALF the even slots** (cell 2 carries plane 3 — attempt-3
   condition 13, the case between the two extremes).
4. Pointer/modulo arithmetic across lines: odd/even mods
   separately, negative modulo with the 18-bit wrap, **the
   mode-aware gate both ways: planes > bpu not advanced, AND hires
   BPU=5/6 advances NO plane-5/6 pointer (CC-16's coverage — the
   fourth attempt's condition 5)**.
5. The seven-case arithmetic table of §4, reproduced by test —
   including hires $3C/$D0 = 39 and the hires scroll $38/$D4 = 41.
6. Per-slot enables: BPLEN/DMAEN cleared mid-line stop the next
   fetch; pointers hold.
7. Vertical gate boundaries exact (complement rule); mid-line
   DDFSTOP-behind-hpos write fires the modulo at the next CCK; the
   line-wrap backstop.
8. CC-14 (BPU=111 fetches nothing), CC-16 (hires BPU=5/6:
   planes 1-4 fetch, planes 5-6 pointers UNTOUCHED across a full
   line), the clamp cases (a pathological DDF write cannot deny the
   CPU a whole line — the bounded-loop test), the $D8 hires
   suppression.
9. BPLxDAT: fetch lands words; CPU write path; the long-word
   pointer idiom through the two-word path.
10. Determinism: two machines, one fetch-active frame,
    byte-identical. Plus `verify` green everywhere; prior suites
    byte-unchanged except signature threading and the named
    `test_bus_trace.c` reserved-assertion change; **and
    `check_bus_discipline.sh`'s THIRD CHECK** (fourth attempt,
    condition 4): the participant TUs (`am_chipset.c`, `am_cia.c`)
    contain no code call to timed accessors or `am_bus_*` —
    comment text excluded — only `am_memory_storage_*`.

## 8. Accuracy classification (§17.6)

| mechanism | class | note |
|---|---|---|
| Slot map & theft | cycle-accurate in machine time; the unit anchor is a labelled INFERENCE (F-BP2's 8.5/4.5 lead asymmetry — the derivation; `+`/`*` marks — the parity corroboration; SRC-1 records the one discrepancy) | figures' cells on R0395's grid; even-anchor property stated |
| DDF mapping | cycle-accurate | hardware mask + clamp; the seven-case table by test |
| Pointer/modulo/latches | cycle-accurate | masked 18-bit counter; modulo per-CCK boundary with wrap backstop |
| Denise-side (offset, horizontal DIW, pixels, scroll delay) | not this release | stored where sourced |
| CC-14, CC-15 (inverted-after-clamp), **CC-16** (hires BPU=5/6), SRC-1, and the SECOND recorded source conflict (node012B's "160" vs 80/120 — the model at 120) | conventions/residuals | rows at ratification; **SRC-n = SouRce Conflict, coined at R0410** — a recorded discrepancy BETWEEN primary statements, distinct from DS-n simplifications |
