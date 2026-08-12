# Technical Specification — Validation Strategy
Release: R0045_CPU_Move_Absolute_Short

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 21 new tests,
1343 total checks in this suite), covering:

- basic effective-address fetch from the sign-extended absolute
  address
- sign-extension directed-failure test: extension word `0x8000` must
  sign-extend to `0xFFFF8000` (far out of Memory's own 1024-byte
  range), proving sign-extension rather than zero-extension
- zero-address case
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- destination-register-field extraction, full isolation
  (`poison_registers`)
- TWO distinct failure-point tests: the extension-word read failing,
  and the extension word succeeding but the effective-address read
  failing
- misdecode regression against FIVE prior sibling rows: R0025 (plain
  indirect), R0029 (postincrement), R0033 (predecrement), R0037
  (displacement `.L` read), R0041 (indexed `.L` read) — the project's
  first five-sibling non-collision proof
- determinism, and a repeated-N-times test confirming `pc` advances by
  `4*N`

## Regression validation

All nineteen other prior test files require **zero source edits** —
verified via `git status --short` showing no changes outside
`test_cpu_move.c`, `am_cpu.h`, `am_cpu.c`, and `CMakeLists.txt`
(documentation/comment updates only).

Total checks freshly enumerated by direct per-suite execution: 3189
across all twenty suites (1343 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0045 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0045 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 40th consecutive Release. `am_memory.h`/
`.c` are untouched — this Release reuses `am_memory_read16`/`read32`
unchanged, no new Memory primitive needed.

## The property requiring hand-verification beyond automated testing

The new `0xF1FF` MASK shape (fixed low 3 bits, distinguishing this
Release's own row from the other four mode-111 sub-forms) was cross-
checked against Musashi's own raw opcode-table row (`move 32 aw d`,
fetched directly), decoded to confirm both the field positions AND
that the low 3 bits are genuinely fixed rather than wildcarded —
before any implementation code was written.
