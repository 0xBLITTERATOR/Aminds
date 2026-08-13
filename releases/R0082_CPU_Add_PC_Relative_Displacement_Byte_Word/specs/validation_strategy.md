# Technical Specification — Validation Strategy
Release: R0082_CPU_Add_PC_Relative_Displacement_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (extended in place, 25 new tests, 44
new checks, 1901 total checks in this suite), covering, per handler:

- basic sum, destination upper-bits preservation
- full isolation, including confirming every A register is completely
  untouched — the base is the program counter itself
- N/Z boundaries, one representative V/C overflow quadrant per size,
  X mirrors C
- system byte unaffected
- TWO distinct failure-point tests per handler: the extension-word
  read failing, and the effective-address read failing after the
  extension word already succeeded
- misdecode regression against R0061's own byte/word plain-indirect
  row, R0081's own `.L` PC-relative row, and each other's own new
  sibling row within this Release
- determinism

## Regression validation

All other prior test files require **zero source edits**. `test_cpu_move.c`
remains unmodified (the TWENTY-FOURTH consecutive Release to leave it
untouched).

Total checks freshly enumerated by direct per-suite execution: 5827
across all twenty suites (1901 in `test_cpu_add`, 3926 across the
other nineteen, all unchanged from their own pre-R0082 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0082 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds. `am_memory.h`/`.c` are untouched.

## The property requiring hand-verification beyond automated testing

That narrowing R0081's own `.L`-size PC-Relative Displacement shape to
byte/word widths introduces no new base-computation requirement was
confirmed by direct inspection of the resulting handler bodies — each
is a straightforward width-narrowing of the already-proven `.L` shape,
reusing the identical `pc+2` base formula.

## No test-authoring bugs this time

All 25 new tests passed on the first full build/test run.
