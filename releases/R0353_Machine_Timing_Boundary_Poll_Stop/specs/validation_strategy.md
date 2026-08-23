# R0353 — Validation Strategy

## New suite: `tests/machine/test_machine_boundary_poll.c`

1. Poll with level 0: byte-identical step to R0352's clause (iii)
   (regression guard on the wired-in poll).
2. Masked interrupt (level ≤ mask): not taken; no publication; step
   proceeds as clause (iii); `prev_ipl` updated.
3. Taken interrupt: clause (ii) is the whole step — pc at handler,
   frame in storage via TIMED cycles, published CONVENTION 44(5/3),
   cck advanced by 10 CCK granted (+ waits) + 12 remainder; mask
   updated; `stopped` untouched (was 0).
4. STOP halts: after STOP executes, each step = exactly 1 CCK, CPU
   byte-identical across halted steps.
5. STOP exits through clause (ii) only: drive `chipset.ipl` above the
   STOP-loaded mask → next step takes the entry, clears `stopped`,
   charges X-C7; subsequent steps run clause (iii).
6. Level-7 edge: held 7 taken once, not retriggered while held;
   dropping to 0 and re-raising 7 retriggers. Level 7 pierces the
   mask (existing CPU contract, now machine-observable).
7. The structural confirmation (spec Sec 5): frame SR = pre-entry copy
   read back from storage after a wired, timed entry; plus the cited
   code trace in docs.
8. Never-reset posture unchanged; reset zeroes `ipl`, `prev_ipl`,
   `stopped` (state-equality + wiring constancy re-asserted).

## Revisions to existing suites

None expected beyond CMake wiring: the poll with level 0 must keep
every R0352 assertion green (that is test 1's job). `am_cpu.h` CHANGES
in this Release (stopped field + doc comments) — the campaign-era
"zero diff on am_cpu.h" claim ends with R0352 and its ledger; this
Release's own zero-diff list instead pins `am_memory.*`, the grant
loop and the charging engine.

## Zero-diff list for R0353's Gate 4

`include/aminds/am_memory.h`, `src/machine/am_memory.c`,
`include/aminds/am_status.h`, `include/aminds/am_timing.h`,
`src/machine/am_timing.c`, `src/hal/**`, `src/bootstrap/**`, every
`tests/machine/test_cpu_*.c` EXCEPT none (no CPU suite touches the new
field's default-zero), `releases/**` (other than this folder),
`docs/**` (other than nothing — ADR untouched by implementation),
`tests/machine/test_machine_timed_bus.c`,
`test_machine_skeleton.c`, `test_timing_master_clock.c`.
`am_bus.c` diff limited to the new field's init/reset.

## Bare-Metal Target Validation

Not applicable — host-side only.
