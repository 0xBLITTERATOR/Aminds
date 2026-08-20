# Host-Side Validation Report — R0207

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
Running R0002-R0207 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_or` grew from 1844 to 1887 checks (+43, from 25 new test
functions). All checks passed on the first run — zero test-authoring
bugs, the AND R0173 hazard having been avoided proactively.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 include/aminds/am_cpu.h     | ...
 src/machine/am_cpu.c        | ...
 tests/machine/test_cpu_or.c | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `CMakeLists.txt`, `src/hal/rpi4/`,
`tests/machine/test_cpu_and.c`, or any other pre-R0207 test file.

## Result

**PASS.** All acceptance criteria satisfied. OR's own ninth
addressing-mode mechanism, PC-relative Indexed, is established at `.L`
size — its only direction, by real hardware construction.
