# Host-Side Validation Report — R0113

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
Running R0002-R0113 static architecture check...
=== Checking src/machine for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/
[100%] Built target verify
```

`test_cpu_sub` grew from 1683 to 1721 checks (+38, from 20 new test
functions). One check failed on the first run
(`test_sub_l_al_dn_repeated_n_times_is_reproducible`, a test-authoring
bug — Memory/D0 starting values swapped); fixed, then all checks
passed.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 include/aminds/am_cpu.h      | ...
 src/machine/am_cpu.c         | ...
 tests/machine/test_cpu_sub.c | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `CMakeLists.txt`, or any other pre-R0113 test file.

## Result

**PASS.** All acceptance criteria satisfied.
