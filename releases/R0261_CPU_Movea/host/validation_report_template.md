# R0261 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-21

## Build

```
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
$ cmake --build build --target test_cpu_movea
[100%] Built target test_cpu_movea
```

Clean build, zero warnings, including the new `test_cpu_movea`
executable.

## Test Execution

```
$ cmake --build build --target verify
...
=== RESULT: ALL CHECKS PASSED ===
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

New `test_cpu_movea` — 94 checks across 33 tests — passing (after
fixing one own hand-computed `pc`-advancement expectation, caught by
the first run's own `[FAIL]` output). `test_cpu_move`'s own 21 updated
tests pass, confirming MOVEA's own real effect.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                  | ...
 include/aminds/am_cpu.h         | ...
 src/machine/am_cpu.c            | ...
 tests/machine/test_cpu_move.c   | ...
 tests/machine/test_cpu_movea.c  | ... (new file)
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0261 test file other
than `test_cpu_move.c`'s own 21 identified updates.

## Result

**PASS.** All acceptance criteria satisfied. `MOVEA.W/.L <ea>,An` is
correctly decoded across all twelve legal source addressing forms,
touches no CCR flags, and MOVEA.W's own word form correctly
sign-extends and replaces the destination's own entire register.
Twenty-one pre-existing regression tests correctly updated to reflect
MOVEA's own new, real implementation. The twenty-second Release
executed under the CPU Architecture Release Optimization Protocol.
