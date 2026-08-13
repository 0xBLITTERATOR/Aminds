# Technical Specification — Validation Strategy
Release: R0070_CPU_Add_Displacement_Write

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (extended in place, 24 new tests, 54
new checks, 1101 total checks in this suite), covering:

- basic sum WRITTEN TO THE EFFECTIVE ADDRESS (dedicated read-modify-
  write test, using a poison value at the base-alone address to
  confirm it is never written when displacement is nonzero)
- source register (Dn) left completely unchanged
- negative (sign-extended) displacement
- address register left completely unchanged (no auto-modify)
- full isolation
- N/Z boundaries, a full four-quadrant V/C boundary matrix, X mirrors
  C
- system byte unaffected
- A7-as-destination-base in both privilege modes, read-only
- THREE failure-point tests: the extension-word read failing, the
  destination read failing (extension word already consumed), and a
  documented confirmation that in this project's own Memory model a
  successful destination read implies a successful destination write
  (no genuinely separate write-only failure exists)
- misdecode regression against ADD.L (d16,An),Dn (R0069), ADD.L
  Dn,(An) (R0060), and ADDA.L's own opmode-111 shape
- determinism, and a repeated-N-times test confirming `pc` advances by
  `4*N`

## Regression validation

All other prior test files require **zero source edits**. `test_cpu_move.c`
remains unmodified (the TWELFTH consecutive Release to leave it
untouched).

Total checks freshly enumerated by direct per-suite execution: 5027
across all twenty suites (1101 in `test_cpu_add`, 3926 across the
other nineteen, all unchanged from their own pre-R0070 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0070 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds. `am_memory.h`/`.c` are untouched — this
Release reuses `am_memory_read16`/`read32`/`write32` unchanged, all
already existing since R0004/R0008.

## The property requiring hand-verification beyond automated testing

That the three-operation ordering (extension word, then read, then
write) correctly leaves `cpu` untouched (including `pc`) if ANY of the
three fails — not just the last one — was confirmed by direct
inspection of the resulting handler body, mirroring MOVE's own R0038
and ADD's own R0064/R0067 already-established multi-operation shapes.

## No test-authoring bugs this time

All 24 new tests passed on the first full build/test run.
