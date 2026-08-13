# Technical Specification — Validation Strategy
Release: R0064_CPU_Add_Postincrement_Write

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (extended in place, 23 new tests, 51
new checks, 504 total checks in this suite), covering:

- basic sum WRITTEN TO MEMORY (dedicated read-modify-write test)
- address register incremented by exactly 4 AFTER the write
- source register (Dn) left completely unchanged
- full isolation
- N/Z boundaries, a full four-quadrant V/C boundary matrix, X mirrors
  C
- system byte unaffected
- A7-as-destination-address in both privilege modes, confirming
  usp/ssp themselves increment
- TWO failure-point tests: the destination read failing (address
  register untouched), and a documented confirmation that in this
  project's own Memory model a successful read implies a successful
  write (no genuinely separate write-only failure exists)
- misdecode regression against ADD.L (An)+,Dn (R0063), ADD.L Dn,(An)
  (R0060), and ADDA.L's own opmode-111 shape
- determinism, and a repeated-N-times test confirming both `pc`
  advances by `2*N` and the address register advances by `4*N`

## Regression validation

All other prior test files require **zero source edits**. `test_cpu_move.c`
remains unmodified (the sixth consecutive Release to leave it
untouched).

Total checks freshly enumerated by direct per-suite execution: 4430
across all twenty suites (504 in `test_cpu_add`, 3926 across the other
nineteen, all unchanged from their own pre-R0064 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0064 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 59th consecutive Release. `am_memory.h`/
`.c` are untouched — this Release reuses `am_memory_read32`/
`am_memory_write32` unchanged, both already existing since R0004.

## The property requiring hand-verification beyond automated testing

That the postincrement side effect is correctly deferred until the
WRITE (not the read) succeeds was confirmed by direct inspection of
the resulting handler body, mirroring R0029's/R0030's/R0063's own
already-established convention.

## No test-authoring bugs this time

All 23 new tests passed on the first full build/test run.
