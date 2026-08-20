# Host-Side Validation Report — R0205

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-20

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
Running R0002-R0205 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_or` grew from 1740 to 1777 checks (+37, from 20 new test
functions). All checks passed on the first run — zero test-authoring
bugs.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 include/aminds/am_cpu.h     | ...
 src/machine/am_cpu.c        | ...
 tests/machine/test_cpu_or.c | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `CMakeLists.txt`, `src/hal/rpi4/`,
`tests/machine/test_cpu_and.c`, or any other pre-R0205 test file.

## Result

**PASS.** All acceptance criteria satisfied. OR's own eighth
addressing-mode mechanism, PC-relative Displacement, is established at
`.L` size — its only direction, by real hardware construction.
