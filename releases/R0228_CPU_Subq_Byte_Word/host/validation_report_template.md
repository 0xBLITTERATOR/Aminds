# R0228 — Host-Side Validation Report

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

`test_cpu_subq` grew from 43 to 94 checks (+51). Two test-authoring
bugs caught and fixed during Gate 4, before the full `verify` target
was ever run clean:

1. `test_subq_b_targets_correct_register_only`/
   `test_subq_w_targets_correct_register_only` initially computed
   expected values via a full 32-bit subtraction instead of the
   correct narrow-width wraparound - caught by the first
   `./build/test_cpu_subq` run (two `[FAIL]`s), fixed immediately.
2. `test_cpu_addq.c`'s own two SUBQ.B/W-shaped misdecode regressions
   (`0x5300`/`0x5340`) were invalidated by this Release's own new
   opcodes - NOT anticipated in R0227's own Gate 0 notes, caught by
   the first full `cmake --build build --target verify` run (two more
   `[FAIL]`s in `test_cpu_addq`'s own suite), corrected in place.

All checks passed on the subsequent clean runs.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 include/aminds/am_cpu.h        | ...
 src/machine/am_cpu.c           | ...
 tests/machine/test_cpu_addq.c  | ... (2 tests updated)
 tests/machine/test_cpu_subq.c  | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `CMakeLists.txt`, `src/hal/rpi4/`, or any other
pre-R0228 test file.

## Result

**PASS.** All acceptance criteria satisfied. SUBQ.B/W #<data>,Dn is
correctly decoded, including partial-width preservation, full V/C/X
computation at each narrow width, the re-confirmed "V and C never both
set" structural fact, and both SUBQ-to-An exclusions (byte-reserved,
word-real). The SUBQ Dn-direct family is now complete at all three
sizes, matching ADDQ's own R0225-R0226 completion.
