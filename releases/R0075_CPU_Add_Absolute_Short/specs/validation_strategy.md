# Technical Specification — Validation Strategy
Release: R0075_CPU_Add_Absolute_Short

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (extended in place, 22 new tests, 43
new checks, 1528 total checks in this suite), covering:

- basic sum, sign-extension of the extension word into a high 32-bit
  address (confirmed via a directed failure test, since 0xFFFF8000 is
  far outside this project's own 1024-byte interim Memory),
  zero-address
- full isolation, including confirming every A register (not just D
  registers), and usp/ssp, are completely untouched — no register
  operand at all, the first ADD addressing-mode mechanism where this
  is true by construction
- N/Z boundaries, a full four-quadrant V/C boundary matrix, X mirrors C
- system byte unaffected
- TWO distinct failure-point tests: the extension-word read failing,
  and the effective-address read failing after the extension word
  already succeeded (pc NOT advanced in either case)
- misdecode regression against ALL FIVE of ADD's own already-frozen
  ea-mode siblings (`ADD.L (An),Dn` R0059, `ADD.L (An)+,Dn` R0063,
  `ADD.L -(An),Dn` R0066, `ADD.L (d16,An),Dn` R0069,
  `ADD.L (d8,An,Xn),Dn` R0072), `ADD.L Dn,Dn` (R0010), and ADDA.L's
  own opmode-111 shape
- determinism, and a repeated-N-times test confirming `pc` advances by
  `4*N`

## Regression validation

All other prior test files require **zero source edits**. `test_cpu_move.c`
remains unmodified (the SEVENTEENTH consecutive Release to leave it
untouched).

Total checks freshly enumerated by direct per-suite execution: 5454
across all twenty suites (1528 in `test_cpu_add`, 3926 across the
other nineteen, all unchanged from their own pre-R0075 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0075 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds. `am_memory.h`/`.c` are untouched — this
Release reuses `am_memory_read16`/`read32` unchanged, both already
existing since R0004/R0008.

## The property requiring hand-verification beyond automated testing

That the extension-word-read-then-effective-address-read ordering
correctly leaves `cpu` untouched (including `pc`) if EITHER read
fails — not just the second one — was confirmed by direct inspection
of the resulting handler body, mirroring MOVE's own R0045
already-established two-fallible-read shape exactly, but with no base
register read at all.

## No test-authoring bugs this time

All 22 new tests passed on the first full build/test run.
