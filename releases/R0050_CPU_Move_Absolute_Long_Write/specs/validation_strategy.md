# Technical Specification — Validation Strategy
Release: R0050_CPU_Move_Absolute_Long_Write

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 21 new tests, 1631
total checks in this suite), covering:

- basic effective-address store from the 32-bit address formed by a
  single `am_memory_read32` call
- no-sign-extension re-confirmed on the write side
- zero-address case
- source register left unchanged
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- full isolation (`poison_registers`), confirming every A register and
  every other D register is untouched
- TWO distinct failure-point tests: the address-word read failing,
  and the address word succeeding but the effective-address write
  failing (both `cpu` AND `memory` confirmed unmodified)
- misdecode regression against a MOVEA-shaped opcode and SIX prior
  write-direction sibling rows: R0026 (plain indirect), R0030
  (postincrement), R0034 (predecrement), R0038 (displacement write),
  R0042 (indexed write), R0046 (Absolute Short write) — the project's
  first six-sibling non-collision proof on the WRITE side
- determinism, and a repeated-N-times test confirming `pc` advances by
  `6*N` and that repeated writes to the same address leave only the
  last value

## Regression validation

All nineteen other prior test files require **zero source edits** —
verified via `git status --short` showing no changes outside
`test_cpu_move.c`, `am_cpu.h`, `am_cpu.c`, and `CMakeLists.txt`
(documentation/comment updates only).

Total checks freshly enumerated by direct per-suite execution: 3477
across all twenty suites (1631 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0050 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0050 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 45th consecutive Release. `am_memory.h`/
`.c` are untouched — this Release reuses `am_memory_read32`/`write32`
unchanged, no new Memory primitive needed.

## The property requiring hand-verification beyond automated testing

The `0xFFF8` MASK shape reused from R0046, with the sub-mode field
changed to `001`, was cross-checked against Musashi's own raw opcode-
table row (`move 32 al d`, already fetched during R0049's own Gate 0),
re-decoded fresh to confirm the field positions before any
implementation code was written — reused per the "reuse findings, but
re-verify before trusting" discipline.
