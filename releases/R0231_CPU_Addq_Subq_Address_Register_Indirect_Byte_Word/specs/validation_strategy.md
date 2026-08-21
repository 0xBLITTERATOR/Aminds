# Technical Specification — Validation Strategy
Release: R0231_CPU_Addq_Subq_Address_Register_Indirect_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`test_cpu_addq.c` extended with 24 new checks (178 total),
`test_cpu_subq.c` extended with 25 new checks (175 total) - same
dependency-free `[PASS]`/`[FAIL]` style as every prior suite. Per
mnemonic and size:

- returns OK, advances PC by 2;
- basic result written back to memory, with stale surrounding bytes
  preserved (byte width touches only that one byte; word width
  touches only that one word);
- the address register itself is unchanged (no auto-modify);
- N/Z (or the borrow-shaped N+C combination for SUBQ) boundaries;
- the re-confirmed "V and C never both set" boundary sweep at byte
  width;
- X mirrors C;
- system byte unaffected;
- A7's own usp/ssp aliasing, exercised in both privilege modes;
- destination read failure leaves `cpu` completely unchanged;
- a dedicated non-collision regression confirming the `.L` `<ea>`
  shape (R0230's own real opcode) still decodes through its own
  32-bit-wide handler;
- determinism / repeated-execution reproducibility, confirming both
  `cpu` state and resulting memory content.

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## Proactive cross-file check: zero collisions found

`grep`'d both `test_cpu_addq.c` and `test_cpu_subq.c` for this
Release's own four new opcode values BEFORE writing any code,
continuing R0229's/R0230's own established discipline. Found zero
existing misdecode-regression tests using these shapes - no
correction needed, a genuinely different outcome from R0227's/R0228's
own experience.

## Regression validation

Every pre-R0231 test file requires **zero source edits** EXCEPT
`test_cpu_addq.c` and `test_cpu_subq.c` (each extended with a new test
section, no existing tests modified) - verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0231 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`, and `CMakeLists.txt`.

## Zero test-authoring bugs this Release

All checks passed on the first build/test run for both files.
