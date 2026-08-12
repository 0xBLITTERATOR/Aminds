# Technical Specification — Validation Strategy
Release: R0049_CPU_Move_Absolute_Long

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 21 new tests, ~41
new checks, 1588 total checks in this suite), covering:

- basic effective-address fetch from the 32-bit address formed by a
  single `am_memory_read32` call
- explicit confirmation that no sign-extension occurs (contrasted
  against R0045-R0048's own directed-failure sign-extension tests -
  here the same-shaped high-bit-set value is used at an in-range
  address to confirm it is used AS-IS, not sign-extended)
- zero-address case
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- destination-register-field extraction, full isolation
  (`poison_registers`)
- TWO distinct failure-point tests: the address-word read failing
  (four bytes at pc+2), and the address word succeeding but the
  effective-address read failing
- misdecode regression against SIX prior sibling rows: R0025 (plain
  indirect), R0029 (postincrement), R0033 (predecrement), R0037
  (displacement), R0041 (indexed), and R0045 (Absolute Short itself)
  — the project's first six-sibling non-collision proof
- determinism, and a repeated-N-times test confirming `pc` advances by
  `6*N`

## Regression validation

All nineteen other prior test files require **zero source edits** —
verified via `git status --short` showing no changes outside
`test_cpu_move.c`, `am_cpu.h`, `am_cpu.c`, and `CMakeLists.txt`
(documentation/comment updates only).

Total checks freshly enumerated by direct per-suite execution: 3434
across all twenty suites (1588 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0049 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0049 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 44th consecutive Release. `am_memory.h`/
`.c` are untouched — this Release reuses `am_memory_read32` unchanged,
no new Memory primitive needed.

## The property requiring hand-verification beyond automated testing

`am_memory_read32`'s own big-endian byte order was confirmed by
reading its actual implementation in `am_memory.c` directly (not
assumed from documentation or the function's own name), verifying it
matches the real MC68000's own instruction-stream word order for a
32-bit extension-word value before relying on a single call to
correctly form the address.
