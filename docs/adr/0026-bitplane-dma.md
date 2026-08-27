# ADR-0026 — Bitplane DMA: the fetch engine and the threaded storage path

- **Status:** **Proposed** (2026-08-28). Gate 2 independent review
  before freeze (R0398); the meta-corrective governs (sweeps
  executed and shown — the record's first line). Ratification
  Francesco's.
- **Date:** 2026-08-28
- **Release:** R0410 (single release; Gate 3 on Opus per rule 13 —
  the bus API changes shape and the hottest loop gains real work).
- **Amends:** **ADR-0015 Decision 4 — extended** (§24.2 controlled
  redefinition): `am_chipset_tick`'s contract grows a storage view,
  threaded as a CALL ARGUMENT through `enter_one_cck` — the tick
  stops being storage-blind because bitplane DMA IS storage traffic.
  **ADR-0016 D1**: the $DFF000 window's claimed set grows by the
  F-BP1 fetch registers. **CC-13's trigger FIRES** (the enables
  become load-bearing — the register row said this release).
  **I-6's trigger disposition** (Decision 6): partially fired,
  honestly re-anchored. R0395's grid and R0356's parity rule are
  consumed and EXTENDED (Decision 3), not contradicted.
- **Ground truth:** R0410's research record F-BP1…F-BP7 (sweep
  published first), R0409's banked F-AG2/F-AG15 (the slot figures),
  R0395's frozen Figure 6-9 grid, node012B's Figures 6-11/6-12 ASCII
  cells (read from the cache: lores 8-slot unit `[-,4,6,2,-,3,5,1]`,
  hires 4-slot unit `[4,2,3,1]`).

## Context

The Agnus skeleton (R0409) made the beam readable and DMACON real
but gating nothing. This release gives DMACON its first subject: the
bitplane fetch engine — pointers, modulos, the DDF window, and the
slot theft that makes bitplane DMA "Agnus's first real piece of
work" (Roadmap) and the first real perturbation of the arbiter
(H-2/H-3's first stress). There is no Denise: **the observable is
the arbiter and the registers, not pixels** — stolen slots (CPU wait
patterns, bus trace), advancing pointers, modulo arithmetic, and the
BPLxDAT latches as inspectable state.

## Decisions

1. **The claimed register set** (F-BP1's A column, plus the latches):
   BPLCON0 $100 W (stored whole; the fetch engine consumes HIRES and
   BPU2-0; LACE/LPEN/ERSY/GAUD/COLOR/HOMOD/DBLPF stored-not-consumed,
   each named); BPLxPTH/L $0E0-$0F6 W (six 18-bit word pointers:
   PTH bits 18:16, PTL bits 15:1, bit 0 forced 0 — 2^18 words = the
   512 KB chip space, exactly); BPL1MOD/BPL2MOD $108/$10A W (signed
   16-bit, added at each fetch line's end — odd/even planes
   separately); DDFSTRT/DDFSTOP $092/$094 W; DIWSTRT/DIWSTOP
   $08E/$090 W (the VERTICAL half gates the fetch — node002C: "the
   vertical bitplane DMA timing is identical to the display
   windows"; VSTOP's complement rule per F-BP7; the HORIZONTAL half
   is stored-not-consumed until Denise); BPLxDAT $110-$11A W (the
   six landing latches — also CPU-writable, sourced: "may also be
   written by either microprocessor"). **BPLCON1/BPLCON2 are NOT
   claimed** (chip column D — Denise's; writes stay placeholder,
   named).

2. **The fetch engine, defined by its observables.** On a line where
   the vertical window is active (VSTART ≤ vpos < VSTOP) and
   `DMAEN && BPLEN` hold, the engine claims fetch slots inside the
   DDF window and, at each claimed slot, reads one word of chip
   storage at the plane's pointer (post-incrementing by 2), writing
   it into that plane's BPLxDAT latch; at the line's fetch end it
   adds the plane's modulo. **Enable semantics are per-slot** (the
   CC-13 question, decided): `DMAEN && BPLEN` are evaluated at each
   slot — a mid-line disable stops the NEXT fetch, takes back
   nothing, and leaves pointers where they stand. Deterministic,
   per-CCK, and the only reading the per-CCK tick can honestly give.

3. **The slot map — Figures 6-11/6-12 as the pattern, R0356's
   parity as the floor.** Within the DDF window the fetch unit
   repeats every 8 CCK (lores) / 4 CCK (hires), phase-anchored at
   the mapped DDFSTRT, with the plane-per-cell pattern read from the
   figures' own cells: lores `[-,4,6,2,-,3,5,1]` — odd cells carry
   planes 4,2,3,1 (the ≤4-plane case rides slots the CPU never had,
   F-AG3), even cells 2 and 6 carry planes 6 and 5 (**the theft**:
   >4 lores planes steal exactly these); hires `[4,2,3,1]` repeating
   over ALL cells (4 hires planes lock out the CPU during the
   window — F-AG2's own sentence). A plane whose number exceeds BPU
   simply never claims its cell. **The arbiter change:** the bus's
   denial loop, today parity-only, additionally consults a chipset
   predicate for even slots inside an active fetch window
   (`am_chipset_slot_claimed(chipset, timing)` — computed, stateless,
   gated behind one `dmacon` mask test so the idle machine pays one
   AND per CCK). H-2/H-3 acquire their first real competitor;
   their rows update.

4. **The threaded storage path — this release's A5.** The fetch
   must READ chip storage from inside the per-CCK tick, and the
   no-pointer constraint (ADR-0022 D2: nothing in `am_chipset_t`
   may break memcmp determinism) forbids a stored back-pointer,
   while ADR-0015's structural rules forbid `Memory → Bus → Chipset
   → Memory` cycles through stored wiring. **Decision: the storage
   view is threaded as a CALL ARGUMENT, never stored** — the
   beam-read pattern, applied downward: `am_bus_cpu_cycle` and
   `am_bus_elapse` gain a `struct am_memory *storage` parameter
   (their callers all have it: memory passes itself; the machine
   passes its own), `enter_one_cck` passes it to `am_chipset_tick`,
   and the tick's fetch uses the UNTIMED storage sextet
   (`am_memory_storage_read16`) — which is exactly what ADR-0015
   D13 built it for: "DMA participants" consuming no bus slot and
   no machine time of their own (the slot IS the time; the grid
   already charges it). `check_bus_discipline.sh`'s am_cpu-side
   guard is unaffected (the CPU still never touches storage
   accessors); a NULL storage view (bench chipset alone) fetches
   nothing — the bench posture, stated.

5. **Silences and conventions, numbered:** **CC-14** — BPU=111
   ("Value not used", F-BP4: what hardware does is unstated) fetches
   nothing, like BPU=000; discharge: hardware evidence; owner: the
   milestone release flow; register row added. **CC-15** — a DDF
   window whose mapped range exits the line or inverts
   (STOP < START) claims exactly the slots its arithmetic names
   within the line and nothing more (no clamping heroics, no wrap);
   the real hardware's behaviour is unstated and known-pathological;
   discharge: hardware evidence; owner: ditto; row added. The
   scroll/sprite-7 collision (F-BP6) is BANKED for the sprite
   release, not modelled (no sprites exist).

6. **LACE and I-6's trigger — partially fired, honestly.** BPLCON0
   arrives, so LACE is stored — but its timing effect (312/313
   frame alternation, the LOF toggle) is an `am_timing` change with
   no display path to observe it, DEFERRED with its own name: the
   **interlace-timing release**, when a consumer exists. I-6 (LOF=0)
   therefore stands; its register row re-anchors from "the
   bitplane-DMA release" to the interlace-timing release, with this
   release recorded as the carrier's arrival. LPEN likewise stored;
   the light-pen latch stays deferred (no pen).

7. **Scope boundary:** no Denise (no pixels, no BPLCON1/2, no
   colors); no sprites (their windows, their slots, the F-BP6
   collision — banked); no Copper (next component); no interlace
   timing (D6). The horizontal DIW half and the stored-not-consumed
   BPLCON0 bits are Denise's dowry, listed.

## Alternatives considered

- **(A) A stored storage pointer in `am_chipset_t`.** Rejected: one
  pointer breaks five memcmp determinism suites by construction
  (ADR-0022 D2's stated constraint) — the exact hazard the
  no-pointer rule exists for.
- **(B) Execute fetches at machine-step granularity (batch per
  step).** Rejected: slot theft must interleave with the CPU's own
  denial loop per CCK or H-2/H-3's observables are fiction; a batch
  model cannot produce the mid-instruction wait patterns the bus
  trace exists to record.
- **(C) The bus stores a memory pointer.** Rejected: creates the
  stored `Memory → Bus → Memory` cycle ADR-0015's rules ban;
  threading the argument gives the same reach with every edge
  visible at every call site.
- **(D) Claim BPLCON1/2 now (store-only).** Rejected (§6.5): Denise
  decides their semantics; a stored-but-meaningless register invites
  the machinery-pretending-to-work smell ADR-0025 D3 avoided.
- **(E) Model the DDF slot map as data (a per-cck table) instead of
  the unit-pattern formula.** Rejected: the pattern IS the source's
  own presentation (the figures' cells); a 227-entry table would be
  derived from the formula anyway and hides the phase anchor.

## Consequences

- The bus API changes shape (`am_bus_cpu_cycle`/`am_bus_elapse`
  gain the storage argument): every caller updates in one pass —
  memory's accessors, the machine, and every test that drives the
  bus directly (the sweep enumerates them at Gate 3; the argument
  is threaded, so no test's SEMANTICS move, only signatures).
- The per-CCK tick gains the fetch engine behind the one-AND gate;
  the idle cost is measured at Gate 4 as a per-CCK delta (the
  R0408 shape); the infallibility rule holds (storage reads on a
  validated view cannot fail; a NULL view fetches nothing).
- `am_chipset_t` gains scalars only: `bplcon0`, six pointers, two
  modulos, `ddfstrt/ddfstop`, `diwstrt/diwstop`, six `bpl_dat`,
  and the per-line fetch bookkeeping — all memcmp-safe.
- CC-13's row DISCHARGES its trigger clause (the enables now gate a
  real engine; the reset-0 value now has its observable); H-2/H-3
  rows update (first real competitor exists); I-6's row re-anchors
  (D6); CC-14/CC-15 rows are added at ratification, per the
  standing residual-registration rule.
- The five/seven equality-and-wiring helper files: memcmp covers
  the new chipset scalars free; no new pointers, no wiring change
  beyond the threaded arguments (which are not stored and need no
  predicate).
- No oracle covers bitplane DMA; purpose-built tests assert the
  slot map (both resolutions, both parities, the >4-plane theft),
  pointer/modulo arithmetic, per-slot enable semantics, the
  vertical gate, BPLxDAT contents, CPU wait patterns through the
  trace, and determinism.

## Future implications

- Denise consumes BPLxDAT/BPLCON1/2 and the horizontal DIW; the
  Copper writes these registers mid-frame (its MOVE targets); the
  sprite release confronts F-BP6's collision; the interlace-timing
  release discharges D6's deferral and I-6.
- The blitter joins the arbiter as the first DISCRETIONARY
  competitor (ADR-0025's reading), against the priority order
  F-AG1 fixes.
