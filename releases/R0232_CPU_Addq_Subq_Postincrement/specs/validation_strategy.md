# Technical Specification — Validation Strategy
Release: R0232_CPU_Addq_Subq_Postincrement

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`test_cpu_addq.c` extended with 24 new checks (202 total),
`test_cpu_subq.c` extended with 24 new checks (199 total) - same
dependency-free `[PASS]`/`[FAIL]` style as every prior suite. Per
mnemonic:

- returns OK, advances PC by 2;
- basic sum/difference written back to the PRE-increment address;
- the address register is incremented by exactly 4, AFTER the write;
- register-field extraction/isolation (`poison_registers`), confirming
  the correct memory cell, the correct An's own increment, and no
  other register disturbed;
- V and C never both set, re-confirmed at this mechanism;
- X mirrors C;
- system byte unaffected;
- A7's own usp/ssp aliasing, exercised in both privilege modes, with
  the increment applied to usp/ssp exactly as it would be to any
  other An register;
- destination read failure leaves `cpu` completely unchanged - the
  address register is explicitly confirmed NOT incremented;
- a dedicated non-collision regression confirming the Address Register
  Indirect shape (R0230's own real opcode) still decodes through its
  own handler AND does not increment its own An - proving the correct
  handler ran, not just that the numeric result happened to match;
- determinism / repeated-execution reproducibility, confirming both
  `cpu` state and resulting memory content.

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## Proactive cross-file check: zero collisions found

`grep`'d both `test_cpu_addq.c` and `test_cpu_subq.c` for this
Release's own two new opcode values BEFORE writing any code,
continuing R0229-R0231's own established discipline. Found zero
existing misdecode-regression tests using these shapes.

## Regression validation

Every pre-R0232 test file requires **zero source edits** EXCEPT
`test_cpu_addq.c` and `test_cpu_subq.c` (each extended with a new test
section, no existing tests modified) - verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0232 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`, and `CMakeLists.txt`.

## Zero test-authoring bugs this Release

All checks passed on the first build/test run for both files.
