# Technical Specification — Validation Strategy
Release: R0236_CPU_Addq_Subq_Displacement

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`test_cpu_addq.c` extended with 22 new checks (285 total),
`test_cpu_subq.c` extended with 22 new checks (282 total) - same
dependency-free `[PASS]`/`[FAIL]` style as every prior suite. Per
mnemonic:

- returns OK, `pc` advances by exactly 4 (opcode word plus the
  displacement extension word - a new value, every prior mechanism
  advances by 2);
- the result is written to the effective address (`An +
  displacement`), with the base address alone (displacement 0) proven
  untouched via an explicit poison value;
- **the sign-extension proof**: a negative displacement (`0xFFFC` =
  -4) correctly subtracts from the base address, not merely producing
  some numeric result;
- the address register itself is completely unchanged after execution
  - no auto-modify at all;
- register-field extraction/isolation (`poison_registers`);
- V and C never both set, re-confirmed at this mechanism;
- A7's own usp/ssp aliasing, exercised in both privilege modes, used
  purely as a base-register role (no auto-modify to apply to it);
- extension-word read failure leaves `cpu` completely unchanged, `pc`
  NOT advanced;
- a dedicated non-collision regression confirming the Predecrement
  shape (R0234's own real opcode) still decodes through its own
  handler AND decrements its own An;
- determinism / repeated-execution reproducibility, confirming both
  `cpu` state and resulting memory content.

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## Proactive cross-file check: zero collisions found

`grep`'d both `test_cpu_addq.c` and `test_cpu_subq.c` for this
Release's own two new opcode values BEFORE writing any code,
continuing R0229-R0235's own established discipline.

## Address-collision risk: pre-planned, not discovered reactively

Continuing R0235's own proactive application of R0234's own lesson,
every test address in this Release was pre-planned into strictly
separated ranges (opcode+extension-word: `0x000-0x0A0`, data:
`0x100+`) BEFORE any test was written. All checks passed on the first
build/test run for both files - zero test-authoring bugs.

## Regression validation

Every pre-R0236 test file requires **zero source edits** EXCEPT
`test_cpu_addq.c` and `test_cpu_subq.c` (each extended with a new test
section, no existing tests modified) - verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0236 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`, and `CMakeLists.txt`.
