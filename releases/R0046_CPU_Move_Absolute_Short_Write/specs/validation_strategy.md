# Technical Specification — Validation Strategy
Release: R0046_CPU_Move_Absolute_Short_Write

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 21 new tests, 42
new checks, 1385 total checks in this suite), covering:

- basic effective-address store from the sign-extended absolute
  address
- sign-extension directed-failure test, re-verified on the write side:
  extension word `0x8000` must sign-extend to `0xFFFF8000` (far out of
  Memory's own 1024-byte range), proving sign-extension rather than
  zero-extension
- zero-address case
- source register left unchanged (MOVE never modifies its own source)
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- full isolation (`poison_registers`), confirming every A register and
  every other D register is untouched
- TWO distinct failure-point tests: the extension-word read failing,
  and the extension word succeeding but the effective-address write
  failing (both `cpu` AND `memory` confirmed unmodified)
- misdecode regression against a MOVEA-shaped opcode (destination mode
  001) and FIVE prior write-direction sibling rows: R0026 (plain
  indirect), R0030 (postincrement), R0034 (predecrement), R0038
  (displacement write), R0042 (indexed write) - the project's first
  five-sibling non-collision proof on the WRITE side
- determinism, and a repeated-N-times test confirming `pc` advances by
  `4*N` and that repeated writes to the same address leave only the
  last value

## Regression validation

All nineteen other prior test files require **zero source edits** —
verified via `git status --short` showing no changes outside
`test_cpu_move.c`, `am_cpu.h`, `am_cpu.c`, and `CMakeLists.txt`
(documentation/comment updates only).

Total checks freshly enumerated by direct per-suite execution: 3231
across all twenty suites (1385 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0046 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0046 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 41st consecutive Release. `am_memory.h`/
`.c` are untouched - this Release reuses `am_memory_read16`/`write32`
unchanged, no new Memory primitive needed.

## The property requiring hand-verification beyond automated testing

The new `0xFFF8` MASK shape (both destination fields entirely fixed,
only the source register wildcarded) was cross-checked against
Musashi's own raw opcode-table row (`move 32 aw d`, already fetched
during R0045's own Gate 0), re-decoded fresh to confirm the field
positions before any implementation code was written - reused per the
"reuse findings, but re-verify before trusting" discipline rather than
copied without re-checking.

## Test-authoring self-check applied

The indexed-shape non-collision test initially collided the index
register (D0) with the source register (also D0), causing the write
to land at an unintended address and the test to fail on first run.
Caught and fixed during Gate 4 (not a production bug) by using a
distinct index register (D2), matching R0042's own established
pattern of always using a source register distinct from any index
register in test setup.
