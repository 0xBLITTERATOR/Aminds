# Host-Side Validation Report — R0101

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-14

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
Running R0002-R0101 static architecture check...
=== Checking src/machine for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/
[100%] Built target verify
```

`test_cpu_sub` grew from 973 to 1057 checks (+84, from 42 new test
functions), all passing after one test-authoring bug (destination/
source operand order in the V/C overflow tests) was found and fixed
(see `tests/README.md`).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                  | ...
 include/aminds/am_cpu.h         | ...
 src/machine/am_cpu.c            | ...
 tests/machine/test_cpu_sub.c    | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, or any other pre-R0101 test file.

## Result

**PASS.** All acceptance criteria satisfied.
