# Technical Specification — Validation Strategy
Release: R0068_CPU_Add_Predecrement_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (extended in place, 92 new tests, 194
new checks, 991 total checks in this suite), covering four new groups
(`ADD.B -(An),Dn`, `ADD.W -(An),Dn`, `ADD.B Dn,-(An)`, `ADD.W
Dn,-(An)`), each with:

- basic sum, destination upper-bits preservation (read direction) or
  sum written to Memory at the new (decremented) address (write
  direction)
- address register decremented by the correct amount for a NORMAL
  (non-A7) register
- a dedicated decrement-before-access / read-modify-write ordering
  test, including a poison value confirming the original address is
  never read/written
- full isolation (`poison_registers`)
- N/Z boundaries, a full four-quadrant V/C boundary matrix, X mirrors C
- system byte unaffected
- **the A7 byte-size predecrement exception, re-confirmed for ADD for
  the first time**: dedicated `..._uses_usp_for_a7_in_user_mode_and_
  decrements_by_two` / `..._uses_ssp_for_a7_in_supervisor_mode_and_
  decrements_by_two` tests at BYTE size (both directions), confirming
  usp/ssp decrement by 2, not 1 — contrasted directly against the
  normal -1 in each group's own `targets_correct_registers_only` test;
  WORD size confirms the ordinary -2 with no exception framing needed
- a read-failure test (address register untouched); the write
  direction adds the same "read succeeds implies write succeeds in
  this project's own flat Memory model" documented confirmation R0067
  already established
- misdecode regression against the OTHER three siblings within this
  Release's own new opmode/ea-mode space, R0061's/R0062's own byte/
  word plain-indirect rows, R0065's own byte/word postincrement rows,
  R0066's/R0067's own `.L` predecrement rows, and ADDA's own
  opmode-111 shape
- determinism, and a repeated-N-times test confirming `pc` advances by
  `2*N`, the address register decrements by the correct amount `*N`,
  and (read direction only) the accumulator behavior reading four
  DIFFERENT (decremented) addresses, mirroring R0066's own `.L`-size
  test structure and applying R0065's own already-recorded lesson
  (each iteration needs its own separate Memory address, not one fixed
  address) from the very first test written this time

## Regression validation

All other prior test files require **zero source edits**. `test_cpu_move.c`
remains unmodified (the TENTH consecutive Release to leave it
untouched).

Total checks freshly enumerated by direct per-suite execution: 4917
across all twenty suites (991 in `test_cpu_add`, 3926 across the other
nineteen, all unchanged from their own pre-R0068 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0068 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds. `am_memory.h`/`.c` are untouched — this
Release reuses `am_memory_read8`/`read16`/`write8`/`write16`
unchanged, all already existing since R0027/R0028.

## The property requiring hand-verification beyond automated testing

That `predecrement_byte_amount` (R0035, file-local to `am_cpu.c`) is
genuinely reusable unchanged at a new (ADD's own) call site — for both
a pure-read handler and, for the first time, a predecrement
read-modify-write handler — was confirmed by direct inspection of both
new byte-sized handler bodies against MOVE's own already-established
byte-size predecrement handlers.

## No test-authoring bugs this time

All 92 new tests passed on the first full build/test run — R0065's
own already-recorded repeated-N-times lesson (each iteration needs a
separate Memory address, not a single fixed one) was applied
proactively from the start, along with careful attention to the
correct decrement amounts in every misdecode test.
