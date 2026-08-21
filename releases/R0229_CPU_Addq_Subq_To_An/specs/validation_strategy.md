# Technical Specification — Validation Strategy
Release: R0229_CPU_Addq_Subq_To_An

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`test_cpu_addq.c` extended with 26 new checks (120 total),
`test_cpu_subq.c` extended with 22 new checks (116 total) - same
dependency-free `[PASS]`/`[FAIL]` style as every prior suite. Per
mnemonic:

- returns OK, advances PC by 2, no extension words;
- basic sum/difference correctness;
- the quick-data field's "0 means 8" encoding rule;
- **the full-32-bit-update proof**: a starting value chosen so the
  arithmetic must ripple/borrow across the 16-bit boundary
  (`0x0000FFFF + 1 = 0x00010000` for ADDQ.W;
  `0x00010000 - 1 = 0x0000FFFF` for SUBQ.W), which would be IMPOSSIBLE
  if the handler only touched the low 16 bits;
- **the `.W`/`.L` identical-computation proof**: both forms executed
  against the same starting value from independent CPU instances,
  confirmed byte-for-byte identical results;
- **the completely-untouched-CCR proof**: starting values and a
  pre-set SR chosen to trip every flag bit if the CCR were mistakenly
  touched, confirmed byte-for-byte SR equality before/after;
- A7's own usp/ssp aliasing, exercised in both privilege modes;
- register-field extraction/isolation (`poison_registers`), confirming
  the correct An register (not D-registers) is touched and no other
  register is disturbed;
- determinism / repeated-execution reproducibility.

**FOUR regressions updated in place** (a proactive Gate-0 correction,
not a reactive Gate-4 discovery): two tests each in `test_cpu_addq.c`
and `test_cpu_subq.c` that previously asserted
`AM_ERROR_OPCODE_NOT_IMPLEMENTED` for the word/`.L` ADDQ/SUBQ-to-An
shapes now assert the real effect. The BYTE-shaped equivalents in both
files correctly remain unchanged (still `NOT_IMPLEMENTED` - no real
hardware form exists at that width).

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## A genuine test-authoring bug caught and fixed during Gate 4

The initial draft of every new test in this Release used memory
addresses in the `0x400`-`0x4C0` range, exceeding
`AM_MEMORY_INTERIM_SIZE` (1024 bytes). Every new test failed
uniformly with `AM_ERROR_INVALID_ARGUMENT` - diagnosed via a
standalone scratch reproduction (not blind guessing) that isolated the
failure to the opcode fetch itself, not instruction decode. Fixed by
moving every new address into the valid `0x000`-`0x0D0` range. This
was a test-infrastructure mistake, not evidence of any flaw in the new
mechanism itself - confirmed by the fact that a hand-verified `MASK &
opcode == MATCH` computation (done via the same scratch reproduction)
matched expectations exactly once addresses were in bounds.

## Regression validation

Every pre-R0229 test file requires **zero source edits** EXCEPT
`test_cpu_addq.c` and `test_cpu_subq.c` (each with 2 tests updated in
place plus new test sections) - verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0229 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`, and `CMakeLists.txt`.
