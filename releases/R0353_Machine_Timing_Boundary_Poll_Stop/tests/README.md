# R0353 — Test Contribution

Written BEFORE the implementation (Manifest Sec 5.1/5.5), against
`specs/validation_strategy.md` and the binding numbers in
`specs/boundary_poll_stop_semantics.md` Sec 6.

**New file:** `tests/machine/test_machine_boundary_poll.c` — 959 lines,
the validation strategy's eight behavioural tests (across ten functions
— tests 3 and 6 are each split in two, see below) plus one
argument-validation function for the surface this Release adds, **135
checks**.

The eight, and the numbers each pins:

1. **The poll at level 0 changes nothing** — a NOP step still charges
   **exactly 2 CCK** and publishes the same EXACT `4(1/0)`; `prev_ipl`
   stays 0; and the regression guard proper is a second, identically
   seeded machine compared under **state equality**. If wiring the poll
   in had cost a bus cycle, a tick or a publication, that comparison is
   where it would show.
2. **A masked interrupt is declined, and the step is clause (iii)** —
   with the mask at 5 (loaded by a real `MOVE #$2500,SR`, stepped), a
   presented level 5 is inhibited: the NOP executes, `ssp` is unmoved,
   the step charges 2 CCK, the published field holds the NOP's own cell
   and not X-C7. `prev_ipl` **is** updated to 5 — the history records
   what was PRESENTED, never what was taken.
3. **A taken interrupt IS the whole step** — pc at the level-5
   autovector's handler, the 6-byte frame pushed, the mask raised to 5,
   `stopped` untouched, **CONVENTION 44(5/3)** published, and the step
   charging **exactly 22 CCK** from an even boundary. The 10 + 12 split
   is measured separately on a second machine by calling the entry
   primitive directly on the wired bus: **5 granted word cycles, 10
   CCK**, remainder 12.
   - **3b, X-P16** — the same entry's real `(2/3)` against the published
     `(5/3)`, asserted with the recorded-difference discipline (see
     `docs/README.md` Sec 2). The test also asserts `4*(r+w) <= n` for
     X-C7's own cell, so a taken entry provably cannot reach X-C6's
     negative-remainder branch.
4. **STOP halts** — `cpu.stopped == 1` after the STOP step (which itself
   charges X-C1's `8(2/0)` = 4 CCK); ten further steps cost **exactly 10
   CCK, one each**; the CPU is **byte-identical** across all ten; `pc`
   does not advance; no cycle is granted; the published field still
   reads STOP's own cell, because a halted step executes nothing.
5. **STOP exits through clause (ii) and through nothing else** — a level
   AT the STOP-loaded mask leaves the CPU halted at 1 CCK per step; a
   level above it takes the entry, clears `stopped` (**inside the CPU
   module**, never from the machine loop), raises the mask, publishes
   X-C7 and charges **23 CCK — 22 documented plus one parity-denial
   CCK**, for the reason recorded in `docs/README.md` Sec 3. The step
   after that is clause (iii) again.
6. **Level 7 is EDGE-sensitive** — a 0 → 7 transition is taken (piercing
   a mask of 7, which reset leaves); two further steps with 7 still held
   execute the handler's own NOPs at 2 CCK each and take nothing;
   dropping to 0 and re-raising 7 retriggers.
   - **6b, the complement**: a HELD level 6 retriggers as soon as the
     handler lowers the mask — levels 1–6 are LEVEL-sensitive, and the
     edge rule must never be generalised to them. `prev_ipl` carries 6
     throughout and gates nothing.
7. **The structural confirmation (spec Sec 5(a))** — after a wired,
   timed, taken entry the frame is read back **through the untimed
   storage sextet**: the pushed SR is `$2205`, the PRE-entry copy, mask
   included, against a live `$2605`; the pushed PC is the address of the
   instruction that would have been executed. The test also asserts that
   the two values genuinely differ, so it exercises the ordering
   property rather than passing through a case where both coincide.
8. **Reset zeroes the new state; the bench posture survives** — `ipl`,
   `prev_ipl` and `stopped` are all 0 at init and all returned to 0 by
   reset (having been driven non-zero first); reset still ends at
   `cck == 20`; a never-reset machine still steps from `pc == 0`; and
   two machines driven for 40 steps through **all three clauses** —
   STOP, halted steps, a taken entry, ordinary instructions — are
   state-equal, with the two new state fields inside the comparison.

**Plus** `test_new_api_argument_validation` — the error-contract
coverage every module carries, for `am_chipset_ipl`: NULL chipset, NULL
output, uninitialized chipset, no write through a rejected output
pointer, and no machine time advanced by the read. No new status code is
introduced.

## Revised frozen suite (disclosed, one cause)

**`tests/machine/test_cpu_timing_exposure.c`** (+3 checks, 86 → 89).
`test_the_interrupt_primitive_publishes_nothing` →
`test_the_interrupt_primitive_publishes_convention_x_c7`.

This revision was **NOT foreseen** by `specs/validation_strategy.md`,
whose zero-diff list expected every `tests/machine/test_cpu_*.c` to be
untouched on the grounds that "no CPU suite touches the new field's
default-zero". That grounds is correct about `stopped` and silent about
publication: R0326 had written a test asserting the **absence** of a
publication from this primitive, "until H-6 … is resolved at the
bus-wiring Release". R0353 is that Release, and ADR-0015 Decision 10
resolved it the other way — H-6 stays open and the printed cell is
published as a numbered CONVENTION. A test asserting the absence of
required behaviour cannot survive the Release that adds it.

Rewritten, not replaced, following R0345's and R0352's precedent: the
fact it fixed — that this primitive's publication behaviour is
deliberate and asserted rather than incidental — survives under a name
that says what it now asserts, the superseded expectation is recorded in
the function's own header comment, and the not-taken case (which really
does still publish nothing) is asserted alongside the taken one. Nothing
else in that suite changed. Full reasoning: `docs/README.md` Sec 1.

## Two test-authoring bugs, recorded rather than silently corrected

Both were in this Release's own new suite, and both were real
misunderstandings of the model rather than typos.

1. `test_reset_zeroes_the_new_state_and_the_bench_posture_survives`
   raised `chipset.ipl` to 7 **before** stepping the STOP instruction.
   The poll runs first, so the entry was taken and STOP never executed
   at all — the machine ended up running in a handler with `stopped`
   still 0. Fixed by raising the level after STOP has halted the CPU,
   and by choosing `STOP #$2700` so the mask inhibits it; the ordering
   constraint is now written into the test's own comment, because it is
   a property of the step and not of the test.
2. `test_stop_exits_only_through_a_taken_interrupt` asserted that the
   wake-up step charges X-C7's 22 CCK. It measured 23, for a real and
   interesting reason — see `docs/README.md` Sec 3. The assertion is now
   **23 = 22 + 1**, derived from the parity the test asserts
   immediately beforehand, with the re-phasing asserted afterwards.

Every other check in the new suite passed on its first run.

## Bare-Metal Target Validation

Not applicable — see `target/NOT_APPLICABLE.md`. What this Release would
eventually need on hardware, if anything ever did, is recorded there
rather than left implied.
