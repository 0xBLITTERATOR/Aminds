# Technical Specification — Validation Strategy
Release: R0238_CPU_Addq_Subq_Indexed

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`test_cpu_addq.c` extended with 26 new checks (337 total),
`test_cpu_subq.c` extended with 26 new checks (334 total) - same
dependency-free `[PASS]`/`[FAIL]` style as every prior suite. Per
mnemonic:

- returns OK, `pc` advances by exactly 4;
- the result is written to the three-term effective address, with the
  base address alone (nonzero index/displacement) proven untouched via
  an explicit poison value;
- **the address-register-as-index proof**: an address register (A3),
  not just a data register, correctly serves as the index;
- BOTH the base register AND the index register are completely
  unchanged after execution - no auto-modify at all, for either;
- register-field extraction/isolation (`poison_registers`);
- V and C never both set, re-confirmed at this mechanism;
- A7's own usp/ssp aliasing, exercised in BOTH roles (base register,
  index register) and BOTH privilege modes - four combinations total;
- extension-word read failure leaves `cpu` completely unchanged;
- a dedicated non-collision regression confirming the Displacement
  shape (R0236's own real opcode) still decodes through its own
  handler;
- determinism / repeated-execution reproducibility, confirming both
  `cpu` state and resulting memory content.

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## Proactive cross-file check: zero collisions found

`grep`'d both `test_cpu_addq.c` and `test_cpu_subq.c` for this
Release's own two new opcode values BEFORE writing any code,
continuing R0229-R0237's own established discipline.

## Address-collision risk: pre-planned, not discovered reactively

Continuing R0235's/R0236's/R0237's own proactive application of
R0234's own lesson, every test address in this Release was pre-planned
into strictly separated ranges (opcode+extension-word: `0x1A0-0x260`,
data: `0x2E0+`) BEFORE any test was written. All checks passed on the
first build/test run for both files - zero test-authoring bugs.

## Regression validation

Every pre-R0238 test file requires **zero source edits** EXCEPT
`test_cpu_addq.c` and `test_cpu_subq.c` (each extended with a new test
section, no existing tests modified) - verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0238 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`, and `CMakeLists.txt`.
