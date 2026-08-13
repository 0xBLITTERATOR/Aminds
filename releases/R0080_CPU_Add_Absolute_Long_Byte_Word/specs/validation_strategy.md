# Technical Specification — Validation Strategy
Release: R0080_CPU_Add_Absolute_Long_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (extended in place, 49 new tests, 86
new checks, 1821 total checks in this suite), covering, per handler:

- basic sum (read direction) / write-back preserving the destination's
  own upper bits (write direction)
- full isolation, including confirming every A register, including A7
  (usp/ssp), is completely untouched
- N/Z boundaries, one representative V/C overflow quadrant per size,
  X mirrors C
- system byte unaffected
- distinct failure-point tests per handler: the address-word read
  failing, and the effective-address read/write failing after the
  address word already succeeded
- misdecode regression against R0061's/R0062's own byte/word
  plain-indirect rows, R0075's own `.W` sibling, R0078's/R0079's own
  `.L` absolute-long rows, and each other's own new sibling rows
  within this Release
- determinism

## Regression validation

All other prior test files require **zero source edits**. `test_cpu_move.c`
remains unmodified (the TWENTY-SECOND consecutive Release to leave it
untouched).

Total checks freshly enumerated by direct per-suite execution: 5747
across all twenty suites (1821 in `test_cpu_add`, 3926 across the
other nineteen, all unchanged from their own pre-R0080 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0080 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds. `am_memory.h`/`.c` are untouched.

## The property requiring hand-verification beyond automated testing

That byte/word Absolute Long is a genuinely distinct MC68000 mechanism
(not a redundant re-encoding of Absolute Short at narrower operand
sizes) was confirmed by direct inspection of the cached Musashi
opcode-table source's own allowed-ea legends, before any code was
written — this was the Release's own primary Gate-0 deliverable,
resolving an open question explicitly flagged in
`CPU_MILESTONE_STATE.md` at R0079's own freeze.

## No test-authoring bugs this time

All 49 new tests passed on the first full build/test run.
