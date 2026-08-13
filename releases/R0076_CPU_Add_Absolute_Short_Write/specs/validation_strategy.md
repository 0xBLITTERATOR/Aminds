# Technical Specification — Validation Strategy
Release: R0076_CPU_Add_Absolute_Short_Write

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (extended in place, 24 new tests, 44
new checks, 1572 total checks in this suite), covering:

- basic sum written back to the effective address (destination's own
  old value read, summed with the source Dn, written back), source
  register unchanged
- sign-extension of the extension word into a high 32-bit address
  (confirmed via a directed failure test), zero-address
- full isolation, including confirming every A register (not just D
  registers) is completely untouched — no register operand at all
- N/Z boundaries, a full four-quadrant V/C boundary matrix, X mirrors C
- system byte unaffected
- THREE distinct failure-point tests: the extension-word read failing,
  the destination read failing after the extension word already
  succeeded, and a dedicated "read implies write" success confirmation
  (this project's own flat Memory model shares one bounds check between
  read and write at the same address, so no genuinely separate
  write-only failure exists, documented explicitly rather than
  fabricated, mirroring R0060's/R0064's/R0067's/R0070's own equivalent
  finding)
- misdecode regression against R0075's own new read-direction row
  PLUS every other ADD write-direction sibling (`ADD.L Dn,(An)`
  R0060, `ADD.L Dn,(An)+` R0064, `ADD.L Dn,-(An)` R0067,
  `ADD.L Dn,(d16,An)` R0070, `ADD.L Dn,(d8,An,Xn)` R0073),
  `ADD.L Dn,Dn` (R0010), and ADDA.L's own opmode-111 shape
- determinism, and a repeated-N-times test confirming `pc` advances by
  `4*N`

## Regression validation

All other prior test files require **zero source edits**. `test_cpu_move.c`
remains unmodified (the EIGHTEENTH consecutive Release to leave it
untouched).

Total checks freshly enumerated by direct per-suite execution: 5498
across all twenty suites (1572 in `test_cpu_add`, 3926 across the
other nineteen, all unchanged from their own pre-R0076 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0076 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds. `am_memory.h`/`.c` are untouched — this
Release reuses `am_memory_read16`/`read32`/`write32` unchanged, all
already existing since R0004/R0008/R0009.

## The property requiring hand-verification beyond automated testing

That the MASK shape genuinely stays `0xF1FF` for the write direction
(not a different shape the way MOVE's own write direction needed) was
confirmed by direct bit construction and by explicitly comparing ADD's
own single-`<ea>`-field opcode format against MOVE's own
two-independent-field format, rather than assumed from the "R0075 used
0xF1FF" precedent alone.

## No test-authoring bugs this time

All 24 new tests passed on the first full build/test run.
