# R0227 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-21

## Build

```
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
```

Clean build, zero warnings.

## Test Execution

```
$ cmake --build build --target verify
...
=== RESULT: ALL CHECKS PASSED ===
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_subq` — new file, 43 checks, all passed after one
Gate-4-caught correction to `test_cpu_addq.c` (its own
`OPCODE_SUBQ_L_SHAPE` misdecode regression, invalidated by SUBQ.L
becoming real, updated in place per the established pattern).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                 | ...
 include/aminds/am_cpu.h        | ...
 src/machine/am_cpu.c           | ...
 tests/machine/test_cpu_addq.c  | ... (1 test updated)
 tests/machine/test_cpu_subq.c  | ... (new file)
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any other pre-R0227 test file.

## Result

**PASS.** All acceptance criteria satisfied. SUBQ.L #<data>,Dn is
correctly decoded, including the quick-data field's "0 means 8" rule,
full V/C/X computation, the SUBQ-to-An exclusion, and the genuinely
new symmetric "V and C never both set" structural fact. This opens the
SUBQ mnemonic alongside ADDQ's own completed Dn-direct family.
