# Technical Specification — Validation Strategy
Release: R0073_CPU_Add_Indexed_Write

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (extended in place, 23 new tests, 50
new checks, 1366 total checks in this suite), covering:

- basic sum WRITTEN TO THE EFFECTIVE ADDRESS (dedicated read-modify-
  write test, using a poison value at the base-alone address to
  confirm it is never written)
- source register (Dn) left completely unchanged
- address register as index
- no auto-modify side effect for EITHER the base or the index register
- full isolation
- N/Z boundaries, a four-quadrant V/C boundary matrix, X mirrors C
- system byte unaffected
- A7-as-base AND A7-as-index in both privilege modes (write direction)
- TWO failure-point tests: the extension-word read failing, and the
  destination read failing after the extension word already succeeded
- misdecode regression against ADD.L (d8,An,Xn),Dn (R0072), ADD.L
  Dn,(An) (R0060), and ADDA.L's own opmode-111 shape
- determinism, and a repeated-N-times test confirming `pc` advances by
  `4*N`

## Regression validation

All other prior test files require **zero source edits**. `test_cpu_move.c`
remains unmodified (the FIFTEENTH consecutive Release to leave it
untouched).

Total checks freshly enumerated by direct per-suite execution: 5292
across all twenty suites (1366 in `test_cpu_add`, 3926 across the
other nineteen, all unchanged from their own pre-R0073 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0073 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds. `am_memory.h`/`.c` are untouched — this
Release reuses `am_memory_read16`/`read32`/`write32` unchanged, all
already existing since R0004/R0008.

## The property requiring hand-verification beyond automated testing

That the brief-extension-word decode composes correctly with the
read-modify-write shape — the three-term-sum address is computed once
and reused for both the internal read and the final write — was
confirmed by direct inspection of the resulting handler body,
mirroring R0070's own already-established composition of R0060's
read-modify-write shape with R0069's extension-word-first ordering.

## No test-authoring bugs this time

All 23 new tests passed on the first full build/test run.
