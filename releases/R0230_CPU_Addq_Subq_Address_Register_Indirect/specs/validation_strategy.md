# Technical Specification — Validation Strategy
Release: R0230_CPU_Addq_Subq_Address_Register_Indirect

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`test_cpu_addq.c` extended with 34 new checks (154 total),
`test_cpu_subq.c` extended with 34 new checks (150 total) - same
dependency-free `[PASS]`/`[FAIL]` style as every prior suite. Per
mnemonic:

- returns OK, advances PC by 2, no extension word;
- basic sum/difference written back to memory at the correct address;
- the address register itself is unchanged (no auto-modify);
- register-field extraction/isolation (`poison_registers`), confirming
  the correct memory cell and only that An register are touched;
- N/Z boundaries;
- V boundary facts, plus the re-confirmed "V and C never both set"
  boundary sweep;
- X mirrors C;
- system byte unaffected;
- A7's own usp/ssp aliasing, exercised in both privilege modes;
- destination read failure leaves `cpu` completely unchanged;
- destination write failure - re-confirming the shared-bounds-check
  finding (proving the SUCCESS path, since a genuinely separate
  write-only failure point doesn't exist in this project's own flat
  Memory model);
- misdecode regressions: the Dn-direct shape (mode 000, R0225's/
  R0227's own real opcode) and the An-direct shape (mode 001, R0229's
  own real opcode) both still decode through their OWN handlers - the
  An-direct check additionally confirms the CCR stays untouched,
  proving the flag-untouched handler ran, not the new full-CCR one;
- determinism / repeated-execution reproducibility, confirming both
  `cpu` state AND resulting memory content are byte-for-byte
  identical across independent runs.

**ONE regression updated in place per file** (a proactive Gate-0
correction, applying R0229's own successfully-established discipline):
`test_addq_does_not_misdecode_addq_l_ai_shaped_opcode` and
`test_subq_does_not_misdecode_subq_l_ai_shaped_opcode`, both
previously asserting `AM_ERROR_OPCODE_NOT_IMPLEMENTED`, now assert the
real effect.

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## Regression validation

Every pre-R0230 test file requires **zero source edits** EXCEPT
`test_cpu_addq.c` and `test_cpu_subq.c` (each with 1 test updated in
place plus a new test section) - verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0230 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`, and `CMakeLists.txt`.

## Zero test-authoring bugs this Release

Unlike R0229's own out-of-bounds address mistake, every new test in
this Release used addresses within the established, already-verified-
safe `0x000`-`0x220` range from the first draft - all checks passed on
the first build/test run for both files.
