# Bitplane DMA — Design Document (R0410, Gate 1, revision 2)

**Status:** design for ADR-0026 revision 2 (rev 1 FAILED Gate 2; all
fifteen conditions applied — the sixth completeness erratum is on the
record's own head). Ground truth: F-BP1…F-BP13 + the run F-BP6
cross-check (DS-5).

## 1. State (all scalars, chipset-owned, memcmp-safe)

| field | type | reset (explicit in `am_chipset_reset` — every line, named) | note |
|---|---|---|---|
| `bplcon0` | uint16 | 0 — LPEN/LACE/ERSY zero is **sourced** ("reset on power up", node0022); the remaining bits' zero is convention (CC-13's regime) | engine consumes HIRES(15), BPU(14-12) |
| `bpl_pt[6]` | uint32 | 0 | 18-bit WORD pointer as byte address: bits 18:1 live, bit 0 forced 0, **masked to bits 18:1 after EVERY update** (increment and modulo add alike — the infallibility precondition) |
| `bpl1mod`, `bpl2mod` | int16 | 0 | signed; per F-BP10's definition |
| `ddfstrt`, `ddfstop` | uint16 | 0 | stored as written; consumed through the mask AND the clamp (§4) |
| `diwstrt`, `diwstop` | uint16 | 0 | vertical halves consumed (VSTOP complement rule); horizontal stored for Denise |
| `bpl_dat[6]` | uint16 | 0 | landing latches; CPU-writable (sourced) |
| `bpl_fetched` | uint8 | 0 | this line's fetch ran (for the modulo add at the DDFSTOP boundary) |

## 2. Register decode delta ($DFF000 word clause)

As ADR-0026 D1 — with the routing WEIGHED (review condition 10): the
25 new selects go through the existing `am_chipset_custom_write`
switch as a **plain-write class** (a `reg >= AM_CHIPSET_CUSTOM_PLAIN`
band whose cases store without the SET/CLR protocol; the function's
header contract is rewritten to name both classes). The rejected
alternative — a separate `am_chipset_agnus_write` entry point — was
weighed and declined: two write entry points for one window would
force the router to know chip internals (the exact §14.2 leak the
CIA-era shape avoided). The derive-at-tail call remains
INTENA/INTREQ/DMACON's own; plain-write cases return before it
(stated in the switch).

## 3. The fetch engine (inside `am_chipset_tick`, storage threaded)

Gate, per CCK, cheapest first:
1. `(dmacon & (DMAEN|BPLEN)) == (DMAEN|BPLEN)` — the idle machine's
   whole cost at the tick. (The denial-loop cost is §5's own item.)
2. **BPU gate: `bpu = (bplcon0 >> 12) & 7; if (bpu == 0 || bpu == 7)
   no fetch`** — BPU=111 is CC-14's explicit clause (review condition
   9), with the clamp-to-6 alternative recorded and rejected in the
   ADR.
3. Vertical window: `VSTART <= vpos < VSTOP` (complement rule).
4. Horizontal: hpos inside the **clamped, masked** window (§4).
5. Cell: `cell = (hpos - ddf_start_cck) % 8`; plane = lores
   `[-,4,6,2,-,3,5,1][cell]` / hires `[4,2,3,1,4,2,3,1][cell]`;
   fetch iff `plane != 0 && plane <= bpu`.
On fetch: `am_memory_storage_read16(storage, bpl_pt[p-1], &word)`;
`bpl_dat[p-1] = word`; `bpl_pt[p-1] = (bpl_pt[p-1] + 2) &
AM_CHIPSET_BPLPT_MASK` (bits 18:1); set `bpl_fetched`.
**At the window's END boundary (the first CCK past the last block —
DDFSTOP-defined, F-BP11's "end-of-line condition … defined by the
data-fetch register, DDFSTOP" — NOT the hpos wrap):** if
`bpl_fetched`, add `bpl1mod` to odd planes' pointers and `bpl2mod`
to even planes' (each add re-masked), clear `bpl_fetched`.
Consequence for the Copper, stated: a MOVE to BPLxPT landing between
DDFSTOP and the line wrap lands AFTER the modulo — the hardware's
own window for pointer reloads.
NULL storage view: no fetch (bench posture). **Overlay-blindness,
stated (review condition 14):** the storage sextet never consults the
ROM overlay (U10) — correct BY DESIGN for a DMA participant: OVL is a
processor-address-space decode property; Agnus fetches physical chip
RAM. **Re-entrancy, argued:** `am_memory_storage_read16` is const on
`am_memory_t`, touches `initialized` and `chip[]` only, and ADR-0015
D2's ordering (validation before the first bus cycle; grant before
transfer) means a nested fetch can never observe a partial accessor —
structural, not convenient.

## 4. The DDF→CCK mapping (re-derived; review condition 1)

- **Masking is hardware** (F-BP8): `start = ddfstrt & 0xF8` (lores) /
  `& 0xFC` (hires); same for stop. The value IS the CCK index
  (F-BP8 + node002C's standard table).
- **Clamp is hardware** (F-BP9): `start = max(start, $18)`,
  `stop = min(stop, $D8)`. The clamp is also what BOUNDS the bus's
  denial loop: a clamped window always leaves hpos 0..$17's twelve
  even slots CPU-eligible every line — no register write can starve
  the CPU for a full line (review condition 3's acceptance test).
- **The window is 8-CCK BLOCKS in BOTH resolutions** (both figures'
  own "timing cycle T…T+7"): blocks at `start, start+8, …`, the LAST
  block being the one whose start ≤ `stop`. Per block: lores fetches
  one word per active plane (odd cells 1/3/5/7 = planes 4/2/3/1;
  even cells 2/6 = planes 6/5 — the theft); hires fetches TWO words
  per plane (`[4,2,3,1]` twice). **Exception, sourced:** a block
  starting AT the $D8 clamp fetches ONE hires word, not two (F-BP9's
  "only one word is fetched at this limit").
- **The anchor is an INFERENCE, labelled** (review condition 6):
  blocks are phase-anchored at the masked-and-clamped start; derived
  from F-BP2's word-count relations (which hold only under this
  spacing), corroborated by the `+`/`*` marks sitting exactly on the
  even cells (F-BP12). Its one cross-check (F-BP6) is RUN and
  recorded as DS-5 (the model follows the figures; node0089's
  single-sprite sentence is the outlier, 2-to-1).
- **The arithmetic, shown against every anchor:**

| case | AHRM | rule gives |
|---|---|---|
| lores $38/$D0 | 20 | blocks $38..$D0 = 20 × 1 = **20** ✓ |
| hires $3C/$D4 | 40 | masked $3C/$D4→$D4&$FC=$D4; blocks $3C..$D4 = 20 × 2 = **40** ✓ |
| lores $18/$D8 | 25 | blocks $18..$D8 = 25 × 1 = **25** ✓ |
| hires $18/$D8 | 49 | 24 blocks × 2 + the $D8 block × 1 = **49** ✓ (the sourced exception) |
| lores $30/$D0 | 21 | blocks $30..$D0 = 21 ✓ |

## 5. The arbiter consultation (bus side; review condition 12)

The predicate is a **static-inline in `am_chipset.h`**
(`am_chipset_bitplane_claims(chipset, hpos, vpos)`), matching
`AM_SLOT_CPU_ELIGIBLE`'s own stated hot-path reasoning — no cross-TU
call in the denial loop. `cpu_slot_is_eligible` consults it for even
slots only (odd claims cannot change a CPU outcome — the parity rule
already denies them). **Cost, scoped honestly:** the idle machine
pays the dmacon mask test per denial-loop iteration and per
ARBITRATED cycle, not merely per tick; measured at Gate 4 as the
per-CCK delta.
**Trace (review condition 13): the sibling treatment** — theft
denials land in a new `uint16_t steal_wait` taken from the record's
remaining reserved half (24 bytes kept; the reserved remainder
asserted zero); `waits` keeps meaning mis-phase denials — H-3's
discrimination preserved, R0408's e_wait precedent followed.

## 6. The threaded storage path (review condition 4)

Signatures — **all four public entry points**: `am_bus_cpu_cycle(bus,
cls, address, is_write, storage)`, `am_bus_elapse(bus, cck,
storage)`, `am_bus_settle(bus, storage)`,
`am_bus_instruction_boundary(bus, published_n, storage)`; internally
`enter_one_cck(bus, storage)` → `am_chipset_tick(chipset, timing,
storage)`. This discharges ADR-0015 D5(iii) verbatim ("idle CCKs tick
Timing and participants") AND consumes ADR-0015 Alternative E3's own
adopted provision ("chipset participants … receive storage access by
parameter and use the storage sextet"). Callers enumerated: memory's
accessors (pass themselves); `am_machine.c`'s seven sites (settle ×4,
boundary ×3) pass `&machine->memory`; tests driving the bus pass
their memory or NULL. The two headers' "makes the cycle impossible"
sentences are amended to "makes it terminate" (§24.2, declared in the
ADR's Amends).

## 7. Acceptance suites (Gate 3 shape)

As rev 1's eight groups, amended: group 3's hires lockout asserts at
**BPU=4** (BPU=1..2 steal nothing — the cells are odd); group 7 adds
the CC-14 explicit-gate case, the CLAMP cases (a pathological DDF
write cannot deny the CPU for a whole line — the bounded-loop test),
the negative-modulo 18-bit wrap, and the $D8 one-word hires
exception; a new group 9 asserts `steal_wait` vs `waits`
discrimination through the trace; group 4 reproduces ALL FIVE
arithmetic anchors of §4's table.

## 8. Accuracy classification (§17.6)

| mechanism | class | note |
|---|---|---|
| Slot map & theft | cycle-accurate in machine time; **the block anchor is a labelled INFERENCE** (F-BP2's relations + the `+`/`*` marks; DS-5 records its run cross-check) | the figures' own cells on R0395's grid |
| DDF mapping | cycle-accurate | hardware mask (F-BP8) + hardware clamp (F-BP9) + the five-anchor table reproduced by test |
| Pointer/modulo/latches | cycle-accurate | storage sextet at the claimed slot; 18-bit mask after every update; modulo at the DDFSTOP boundary (F-BP11) |
| Display offset, horizontal DIW, pixels, scroll delay | not this release | Denise's; stored where sourced |
| CC-14 (BPU=111 no-fetch; clamp-to-6 rejected), CC-15 re-scoped (inverted-after-clamp windows claim nothing), DS-5 | conventions/residuals | rows at ratification, owner + trigger |
