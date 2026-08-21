# Technical Specification — Validation Strategy
Release: R0240_CPU_Addq_Subq_Absolute_Short_Long

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`test_cpu_addq.c` extended with 22 new checks (390 total),
`test_cpu_subq.c` extended with 22 new checks (387 total) - same
dependency-free `[PASS]`/`[FAIL]` style as every prior suite. Per
mnemonic, covering both Absolute Short (AW) and Absolute Long (AL):

- returns OK, `pc` advances by exactly 4 (AW) / 6 (AL - a new value);
- correct result written at each of the three sizes, for both
  mechanisms;
- V and C never both set, re-confirmed at Absolute Short;
- system byte unaffected, confirmed at Absolute Long;
- extension-address read failure leaves `cpu` completely unchanged,
  for both mechanisms;
- a dedicated non-collision regression confirming the Absolute Long
  shape and the Indexed shape (R0238's own real opcode) each still
  decode through their own handler when an Absolute Short opcode is
  also present;
- determinism / repeated-execution reproducibility, for both
  mechanisms.

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`. A7-aliasing tests are
absent by design: neither mechanism reads any register at all for the
destination address, so there is no A7-aliasing surface to test.

## Address planning: pre-planned, not discovered reactively

Every test address was chosen from a pre-planned, strictly separated
opcode+extension-word range (`0x000-0x0FF`) and data range (`0x100+`)
BEFORE any test was written, continuing R0234's own lesson. All checks
passed on the first build/test run for both files.

## Proactive cross-file check: zero collisions found

`grep`'d both `test_cpu_addq.c` and `test_cpu_subq.c` for all twelve
of this Release's own new opcode values BEFORE writing any code.

## Regression validation

Every pre-R0240 test file requires **zero source edits** EXCEPT
`test_cpu_addq.c` and `test_cpu_subq.c` (each extended with a new test
section, no existing tests modified) - verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0240 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`, and `CMakeLists.txt`.
