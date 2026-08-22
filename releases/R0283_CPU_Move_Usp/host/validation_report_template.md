# R0283 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake -S . -B build
$ cmake --build build --target test_cpu_move_usp
[100%] Built target test_cpu_move_usp
```

Clean build, zero warnings. Reconfigure was required before the new
`test_cpu_move_usp` target existed.

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU Move USP - MOVE An,USP, MOVE USP,An - test suite...
=== Aminds CPU Move USP verification (R0283: MOVE An,USP, MOVE USP,An) ===
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_move_usp`'s own 22 checks pass, clean on the first run.
Every other pre-existing test in the repository continues to pass
unchanged (51 suites total, zero failures, confirmed via a zero-count
grep for `[FAIL]` across the entire `verify` run's own output).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                       | ...
 include/aminds/am_cpu.h              | ...
 src/machine/am_cpu.c                 | ...
 tests/machine/test_cpu_move_usp.c    | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, `docs/adr/` (no new ADR), or any
pre-R0283 test file.

## Result

**PASS.** All acceptance criteria satisfied. `MOVE An,USP` and
`MOVE USP,An` are correctly decoded and privileged, `usp` referenced
directly and the An side correctly resolving `reg==7` to `ssp` via
the existing alias helpers with no new logic needed. The forty-fourth
Release executed under the CPU Architecture Release Optimization
Protocol, and the fifth Release extending R0279's own exception-
architecture line of work.
