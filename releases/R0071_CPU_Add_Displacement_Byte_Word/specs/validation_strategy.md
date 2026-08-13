# Technical Specification — Validation Strategy
Release: R0071_CPU_Add_Displacement_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (extended in place, 84 new tests, 163
new checks, 1264 total checks in this suite), covering four new groups
(`ADD.B (d16,An),Dn`, `ADD.W (d16,An),Dn`, `ADD.B Dn,(d16,An)`, `ADD.W
Dn,(d16,An)`), each with:

- basic sum, destination upper-bits preservation (read direction) or
  sum written to Memory at the effective address (write direction,
  with a poison value at the base-alone address proving it is never
  touched)
- negative (sign-extended) displacement
- no auto-modify side effect confirmed for the address register
- full isolation (`poison_registers`)
- N/Z boundaries, a full four-quadrant V/C boundary matrix, X mirrors C
- system byte unaffected
- A7-as-base in both privilege modes, confirmed read-only (usp/ssp
  never modified — explicitly NOT an exception case, unlike
  postincrement/predecrement)
- failure-point tests (extension word read; source/destination read;
  for the write direction, `pc` NOT advanced even though the extension
  word already succeeded)
- misdecode regression against the OTHER three siblings within this
  Release's own new opmode/ea-mode space, R0061's/R0062's own byte/
  word plain-indirect rows, R0069's/R0070's own `.L` displacement rows,
  and ADDA's own opmode-111 shape
- determinism, and a repeated-N-times test confirming `pc` advances by
  `4*N` and (read direction only) the accumulator behavior

## Regression validation

All other prior test files require **zero source edits**. `test_cpu_move.c`
remains unmodified (the THIRTEENTH consecutive Release to leave it
untouched).

Total checks freshly enumerated by direct per-suite execution: 5190
across all twenty suites (1264 in `test_cpu_add`, 3926 across the
other nineteen, all unchanged from their own pre-R0071 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0071 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds. `am_memory.h`/`.c` are untouched — this
Release reuses `am_memory_read8`/`read16`/`write8`/`write16` unchanged,
all already existing since R0027/R0028.

## The property requiring hand-verification beyond automated testing

That neither A7 byte-size exception applies to Displacement addressing
(unlike postincrement/predecrement) was confirmed by direct inspection
of both new byte-sized handler bodies — neither calls
`postincrement_byte_amount` nor `predecrement_byte_amount`, since
Displacement has no auto-modify arithmetic of any kind.

## No test-authoring bugs this time

All 84 new tests passed on the first full build/test run.
