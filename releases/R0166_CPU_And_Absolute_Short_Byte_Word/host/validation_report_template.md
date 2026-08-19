# Host-Side Validation Report — R0166

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-19

## Build

```
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
```

Clean build, zero warnings.

## Test Execution

First run: 2 checks FAILED (`test_and_b_aw_dn_source_read_failure_leaves_cpu_completely_unchanged`
— see `specs/validation_strategy.md` for the root cause and fix). After
the fix:

```
$ cmake --build build --target verify
...
=== RESULT: ALL CHECKS PASSED ===
Running R0002-R0166 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_and` grew from 1385 to 1452 checks (+67, from 38 new test
functions). All checks passed after the one test-authoring fix.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 include/aminds/am_cpu.h      | ...
 src/machine/am_cpu.c         | ...
 tests/machine/test_cpu_and.c | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `CMakeLists.txt`, `src/hal/rpi4/`,
`tests/machine/test_cpu_or.c`, or any other pre-R0166 test file.

## Result

**PASS.** All acceptance criteria satisfied. AND's own Absolute Short
mechanism's own byte/word wave is now complete in the READ direction;
the WRITE direction remains outstanding.
