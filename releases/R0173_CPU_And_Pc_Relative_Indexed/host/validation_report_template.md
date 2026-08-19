# Host-Side Validation Report — R0173

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-19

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
Running R0002-R0173 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_and` grew from 1777 to 1820 checks (+43, from 24 new test
functions). One test-authoring bug caught and fixed during Gate 4 (see
`../specs/validation_strategy.md`); all checks passed after the fix.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 include/aminds/am_cpu.h      | ...
 src/machine/am_cpu.c         | ...
 tests/machine/test_cpu_and.c | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `CMakeLists.txt`, `src/hal/rpi4/`,
`tests/machine/test_cpu_or.c`, or any other pre-R0173 test file.

## Result

**PASS.** All acceptance criteria satisfied. AND's own ninth
addressing-mode mechanism, PC-relative Indexed, is established at `.L`
size — its only direction, by real hardware construction.
