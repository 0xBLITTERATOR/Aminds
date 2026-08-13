# Technical Specification — Validation Strategy
Release: R0072_CPU_Add_Indexed

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (extended in place, 26 new tests, 52
new checks, 1316 total checks in this suite), covering:

- basic sum via the three-term effective-address sum
- data register as index, both word-sized (sign-extended, upper bits
  discarded) and long-sized (full 32-bit, direct contrast using the
  SAME register value to prove the size bit is honored)
- address register as index
- negative (8-bit sign-extended) displacement
- zero-index-and-displacement equivalence to plain indirect
- no auto-modify side effect for EITHER the base or the index register
- full isolation
- N/Z boundaries, a four-quadrant V/C boundary matrix, X mirrors C
- system byte unaffected
- A7-as-base in both privilege modes (read-only)
- A7-as-INDEX in both privilege modes (a genuinely new call site for
  `read_address_register`'s own A7 aliasing)
- TWO failure-point tests: the extension-word read failing, and the
  effective-address read failing after the extension word already
  succeeded
- misdecode regression against ADD.L (An),Dn (R0059), ADD.L (d16,An),Dn
  (R0069), ADD.L Dn,Dn (R0010), and ADDA.L's own opmode-111 shape
- determinism, and a repeated-N-times test confirming `pc` advances by
  `4*N`

## Regression validation

All other prior test files require **zero source edits**. `test_cpu_move.c`
remains unmodified (the FOURTEENTH consecutive Release to leave it
untouched).

Total checks freshly enumerated by direct per-suite execution: 5242
across all twenty suites (1316 in `test_cpu_add`, 3926 across the
other nineteen, all unchanged from their own pre-R0072 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0072 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds. `am_memory.h`/`.c` are untouched — this
Release reuses `am_memory_read16`/`read32` unchanged, both already
existing since R0004/R0008.

## The property requiring hand-verification beyond automated testing

That the brief-extension-word's own four sub-fields (index type,
index register, index size, 8-bit displacement) are decoded at the
exact bit positions MOVE's own R0041 established was confirmed by
direct inspection of both `handle_move_l_ix_dn` and the new
`handle_add_l_ix_dn`, byte-for-byte identical decode logic.

## No test-authoring bugs this time

All 26 new tests passed on the first full build/test run.
