# R0496 — the nasty-off release rule at node012B's own unit

Specification, Gate 1. Authority: Manifest → this release → this spec →
the tests → the implementation. Governing decision: **ADR-0036 Amendment A2
(RATIFIED 2026-09-23)** — D7-A2.1 (the count is over colour clocks),
D7-A2.2 (the release is the next open slot at either parity, recorded in
`blt_released`), D7-A2.3 (the 68000 takes a released odd slot, and only a
released one); C-BL2 rewritten. Evidence: R0495 (`releases/R0495_Demo_Audio_Gaps/`).

## 1. The change, in machine terms

Today (D7 as ratified 2026-09-02): the blitter's BLS* monitor counts
consecutive CPU-ELIGIBLE colour clocks at which a pending CPU access was
refused; at 3, with BLTPRI = 0, the blitter does not claim the next
CPU-eligible clock. The 68000 obtains one access per **8 CCK** against a
busy blit.

After this release (A2): the monitor counts consecutive **colour clocks**
during which a pending ARBITRATED CPU access is unsatisfied — a refused
even slot and a waited odd slot alike; at 3, with BLTPRI = 0, the blitter
releases the **next open slot** (D6's own test) at **either parity**, and
the 68000 takes it. From an even-slot request: refused E, E+1, E+2;
granted E+3 — **3 CCK** of arbitration, and with the access's own two
colour clocks (ADR-0015 D4) **one access per 5 CCK** under continuous
contention, at either request phase (A2 erratum E-C2).

## 2. State

One new scalar, `am_chipset_t.blt_released` (u8), reset 0: **1 in exactly
the colour clock the blitter released**, cleared at the head of every
`blt_tick` like `blt_claimed`, and 0 whenever no blit is running. It is a
per-clock fact for the arbiter, in the pattern of `blt_claimed`; the header
records it as such. No other state changes; `blt_deny_count` keeps its
saturation at 3 (R-3).

## 3. The bus

- `cpu_slot_is_eligible`: the parity test becomes "the slot is even, OR the
  blitter released this clock (`blt_released`)". The three claimant tests
  that follow (bitplanes, Copper, blitter) are unchanged and still apply to
  the released slot — a released slot is by construction unclaimed by all
  three (D6's open test ran before the release), so they pass; keeping
  them is the priority order, stated once.
- The denial loop: the `waits++` branch (an odd, non-released slot while a
  CPU access is pending) now also calls `am_chipset_note_cpu_denied`. The
  trace record's `waits` and `steal_wait` fields keep their definitions
  (mis-phase vs theft); only the monitor's input widens. An odd slot that
  is released is never reached by that branch (the predicate admitted it).

## 4. The chipset (`blt_tick`)

1. Clear `blt_claimed`, `blt_step_kind`, `blt_released` at the head.
2. No blit: clear the flag and the count (and `blt_released`), return.
3. The monitor, **at every colour clock**: if `blt_cpu_denied` → count :=
   min(count + 1, 3), else count := 0; clear `blt_cpu_denied`. If
   BLTPRI = 0 and count ≥ 3 and this slot is OPEN (not REFRESH, not
   `dma_slot_taken`, not `bpl_claimed`, not `cop_claimed`) → count := 0,
   `blt_released` := 1, and the blitter claims and steps nothing this
   clock. If the count is ≥ 3 but the slot is not open, the count HOLDS
   (saturated) and the release happens at the next open slot — the 68000
   could not have used a non-open slot either.
4. The BLTEN/DMAEN gate (R-4: the COUNT runs above it, unchanged; the
   RELEASE decision of step 3 runs below it — a paused blitter holds
   nothing and releases nothing), then D6's open test and the claim,
   unchanged.

**A consequence to record (C-BL2's trigger covers it):** while a blit
RUNS and the Copper's back-to-back MOVEs take every even slot, the 68000
was totally starved under D7 (the released even slot went to the Copper,
which outranks it); under A2 the count — "the 68000 is unsatisfied",
whoever caused it — reaches 3 and the blitter releases an open ODD slot,
which the 68000 takes: one access per 5 CCK during a MOVE run inside a
blit. Without a blit the starvation is unchanged (`test_copper.c` group 9's
exact counts are taken with no blit running).

The release is decided in the SAME clock the count reaches 3 (E+3 for a
request refused at E), because the bus set the flag in E+2 after E+2's
tick and E+3's tick consumes it — the same one-clock latency D7 already
had; A2's count reaches 3 at E+3 because E+1's wait now counts.

## 5. Tests

- `tests/machine/test_blitter.c:1454–1491` (amended where it lives): the
  BLTPRI = 0 access from hpos $40 into the standing blit now takes
  **3 colour clocks** (refused $40, waited $41, refused $42, granted $43);
  the trace record shows `steal_wait = 2`, `waits = 1`; the blit is still
  running; the released cycle costs the blit one colour clock.
- `releases/R0496_Blitter_Nasty_Unit/tests/host/test_blitter_nasty_unit.c`
  (new; includes no other release's file, builds its machine the way
  `test_blitter.c` does):
  1. **even request**: spent 3, `steal_wait 2 / waits 1`, `blt_released`
     was set in $43 and is 0 in $44;
  2. **odd request** (from hpos $41): waited $41, refused $42, waited $43,
     released and granted $44 (count reaches 3 at $44 — the release lands
     on an even slot; spent 3);
  3. **a released slot must be open**: the same even request with a sprite
     fetch owning the odd slot the release would land on (the group-6(c)
     construction) — the count holds and the grant moves to the next open
     slot; spent > 3 by exactly the taken slots;
  4. **the count resets on a satisfied access**: two accesses in a row, the
     second again waits its full three;
  5. **BLTPRI = 1**: the same access is refused for the blit's whole
     remaining span (group 6(a)'s figure unchanged);
  6. **no blit, odd request**: the CPU still waits for the even slot
     (`blt_released` never set) — F-6 holds for the uncontended machine;
  7. **the pause** (BLTEN cleared mid-blit): a paused blit claims nothing,
     so the CPU is not denied by it and the count resets — the access
     completes at its even slot and no release is recorded (the release
     decision sits BELOW the gate: a paused blitter has nothing to
     release; the count itself still runs above it, R-4).
- `tests/check_blitter_structure.sh` gains check **(2b)** — `blt_released`
  is assigned in exactly two places, the head clear and the one release
  site, `blt_claimed`'s own guard — and `blt_released` in check (4)'s reset
  list; **8 checks, all PASS** (a third assignment site injected into a
  scratch copy fails it, which is the check's own bite).

## 6. Acceptance (Gate 4)

- Host: `verify` rc = 0 with the amended and the new tests.
- Host: `releases/R0495_Demo_Audio_Gaps/tools/run_audiotap.c` on the demo:
  **0 HOLD runs ≥ 20 ms in frames 3500–5000 and in 7400–9300** (baseline
  77 and 42).
- Host: R0484's per-step hash / R0474's determinism check unchanged in
  form (two runs identical).
- Board (Francesco): the demo's music without gaps; the R-PO stage's
  ladder read once (A2.5 as corrected by E-C7: the uncontended path gains
  THREE costs — the flag clear per colour clock in `blt_tick`, the inline
  chipset read in the predicate's odd-slot return on every odd iteration
  of the denial loop, the setter call per mis-phase clock — measured, not
  asserted).
- Host (E-M2): the blit-span probe re-run on the merged code — the demo's
  62 × 255 copy must still complete before its next BLTSIZE at vpos 301.
