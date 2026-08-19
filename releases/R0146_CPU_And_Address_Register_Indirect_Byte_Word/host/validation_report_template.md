# Host-Side Validation Report — R0146

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-19

## Build

```
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
```

Clean build, zero warnings.

## Test Execution

A `-Wparentheses` diagnostic in one draft test was caught and fixed
during authoring, before the suite was ever built (see
`tests/README.md`). After the fix:

```
$ cmake --build build --target verify
...
=== RESULT: ALL CHECKS PASSED ===
Running R0002-R0146 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_and` grew from 181 to 245 checks (+64, from 36 new test
functions). All checks passed on the actual first build/test run.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 include/aminds/am_cpu.h      | ...
 src/machine/am_cpu.c         | ...
 tests/machine/test_cpu_and.c | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `CMakeLists.txt`, `src/hal/rpi4/`,
`tests/machine/test_cpu_or.c`, or any other pre-R0146 test file.

## Result

**PASS.** All acceptance criteria satisfied. Address Register
Indirect's own byte/word wave is now 100% complete, READ direction.
