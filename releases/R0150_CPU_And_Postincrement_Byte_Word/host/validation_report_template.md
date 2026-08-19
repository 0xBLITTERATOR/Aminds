# Host-Side Validation Report — R0150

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
Running R0002-R0150 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_and` grew from 387 to 465 checks (+78, from 41 new test
functions). All checks passed on the first run — zero test-authoring
bugs.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 include/aminds/am_cpu.h      | ...
 src/machine/am_cpu.c         | ...
 tests/machine/test_cpu_and.c | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `CMakeLists.txt`, `src/hal/rpi4/`,
`tests/machine/test_cpu_or.c`, or any other pre-R0150 test file.

## Result

**PASS.** All acceptance criteria satisfied. AND's own Postincrement
mechanism's own byte/word wave, read direction, is now complete. The
write-direction byte/word wave remains outstanding before Postincrement
is genuinely 100% complete at every size and direction.
