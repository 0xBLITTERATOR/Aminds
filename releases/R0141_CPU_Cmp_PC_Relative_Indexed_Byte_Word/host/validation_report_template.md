# Host-Side Validation Report — R0141

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-18

## Build

```
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
```

Clean build, zero warnings.

## Test Execution

An address-overlap issue in two draft test functions was caught and
fixed during authoring, before the suite was ever built or run (see
`tests/README.md`). After the fix:

```
$ cmake --build build --target verify
...
=== RESULT: ALL CHECKS PASSED ===
Running R0002-R0141 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_cmp` grew from 960 to 1016 checks (+56, from 32 new test
functions). All checks passed on the actual first build/test run.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 include/aminds/am_cpu.h      | ...
 src/machine/am_cpu.c         | ...
 tests/machine/test_cpu_cmp.c | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `CMakeLists.txt`, `src/hal/rpi4/`, or any other
pre-R0141 test file.

## Result

**PASS.** All acceptance criteria satisfied. CMP's own PC-relative
Indexed mechanism is now 100% complete (the NINTH of ten).
