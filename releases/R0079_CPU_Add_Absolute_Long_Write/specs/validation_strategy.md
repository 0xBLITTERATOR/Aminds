# Technical Specification — Validation Strategy
Release: R0079_CPU_Add_Absolute_Long_Write

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (extended in place, 21 new tests, 40
new checks, 1735 total checks in this suite), covering:

- basic sum written back to the effective address, source register
  unchanged
- NO sign-extension (a directed test using a 32-bit address with its
  own top bit set), zero-address
- full isolation, including confirming every A register (not just D
  registers) is completely untouched
- N/Z boundaries, a full four-quadrant V/C boundary matrix, X mirrors C
- system byte unaffected
- THREE distinct failure-point tests: the address-word read failing,
  the destination read failing after the address word already
  succeeded, and a dedicated write-success confirmation (this
  project's own flat Memory model shares one bounds check between read
  and write at the same address, mirroring R0060's/R0076's own
  equivalent finding)
- misdecode regression against R0078's own new read-direction row,
  R0076's own `.W`-sibling write-direction row, R0060's own
  plain-indirect write row, `ADD.L Dn,Dn` (R0010), and ADDA.L's own
  opmode-111 shape
- determinism, and a repeated-N-times test confirming `pc` advances by
  `6*N`

## Regression validation

All other prior test files require **zero source edits**. `test_cpu_move.c`
remains unmodified (the TWENTY-FIRST consecutive Release to leave it
untouched).

Total checks freshly enumerated by direct per-suite execution: 5661
across all twenty suites (1735 in `test_cpu_add`, 3926 across the
other nineteen, all unchanged from their own pre-R0079 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0079 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds. `am_memory.h`/`.c` are untouched — this
Release reuses `am_memory_read32`/`write32` unchanged, already
existing since R0008/R0009.

## The property requiring hand-verification beyond automated testing

That the write-direction fallible-operation count is genuinely THREE
(not MOVE's own two) was confirmed by direct inspection of both MOVE's
own `handle_move_l_dn_al` (R0050, two operations, no destination read)
and this project's own established ADD read-modify-write shape (R0060,
three operations), rather than assumed from R0076's own matching count
at a different mode-111 sub-form.

## No test-authoring bugs this time

All 21 new tests passed on the first full build/test run.
