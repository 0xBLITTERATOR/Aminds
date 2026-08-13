# Technical Specification — Validation Strategy
Release: R0067_CPU_Add_Predecrement_Write

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (extended in place, 23 new tests, 55
new checks, 797 total checks in this suite), covering:

- basic sum WRITTEN TO THE NEW (decremented) ADDRESS (dedicated
  read-modify-write test, using a poison value at the ORIGINAL address
  to confirm it is never written)
- address register decremented by exactly 4 AFTER the write
- source register (Dn) left completely unchanged
- full isolation
- N/Z boundaries, a full four-quadrant V/C boundary matrix, X mirrors
  C
- system byte unaffected
- A7-as-destination-address in both privilege modes, confirming
  usp/ssp themselves decrement
- TWO failure-point tests: the destination read failing (address
  register untouched), and a documented confirmation that in this
  project's own Memory model a successful read implies a successful
  write (no genuinely separate write-only failure exists)
- misdecode regression against ADD.L -(An),Dn (R0066), ADD.L Dn,(An)
  (R0060), ADD.L Dn,(An)+ (R0064), and ADDA.L's own opmode-111 shape
- determinism, and a repeated-N-times test confirming both `pc`
  advances by `2*N` and the address register decrements by `4*N`

## Regression validation

All other prior test files require **zero source edits**. `test_cpu_move.c`
remains unmodified (the NINTH consecutive Release to leave it
untouched).

Total checks freshly enumerated by direct per-suite execution: 4723
across all twenty suites (797 in `test_cpu_add`, 3926 across the other
nineteen, all unchanged from their own pre-R0067 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0067 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds. `am_memory.h`/`.c` are untouched — this
Release reuses `am_memory_read32`/`am_memory_write32` unchanged, both
already existing since R0004.

## The property requiring hand-verification beyond automated testing

That the decrement-before-access ordering composes correctly with the
read-modify-write shape — the address is computed once and reused for
both the internal read and the final write, with the address register
commit deferred until the write succeeds — was confirmed by direct
inspection of the resulting handler body, mirroring R0064's own
already-established composition of R0060's read-modify-write shape
with R0063's postincrement-on-success ordering.

## No test-authoring bugs this time

All 23 new tests passed on the first full build/test run.
