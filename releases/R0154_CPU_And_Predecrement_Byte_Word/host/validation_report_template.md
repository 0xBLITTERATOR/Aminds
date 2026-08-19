# Host-Side Validation Report — R0154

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
Running R0002-R0154 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_and` grew from 635 to 714 checks (+79, from 41 new test
functions). Two test-authoring bugs were caught by the FIRST actual
build/test run (2 failing checks: `repeated_n_times_is_reproducible`
at both byte and word size) and fixed before this report — see
`specs/validation_strategy.md` for full detail. All checks pass after
the fix.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 include/aminds/am_cpu.h      | ...
 src/machine/am_cpu.c         | ...
 tests/machine/test_cpu_and.c | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `CMakeLists.txt`, `src/hal/rpi4/`,
`tests/machine/test_cpu_or.c`, or any other pre-R0154 test file.

## Result

**PASS.** All acceptance criteria satisfied. Predecrement's own
byte/word wave, read direction, is now complete. The write-direction
byte/word wave remains outstanding.
