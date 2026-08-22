# R0287 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake -S . -B build
$ cmake --build build --target test_cpu_cmpm test_cpu_eor
[100%] Built target test_cpu_cmpm
[100%] Built target test_cpu_eor
```

Clean build, zero warnings. Reconfigure was required before the new
`test_cpu_cmpm` target existed.

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU Compare Memory to Memory - CMPM.B/.W/.L - test suite...
=== Aminds CPU Compare Memory to Memory verification (R0287: CMPM.B/.W/.L) ===
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_cmpm`'s own 15 new tests pass, clean on the first run. All
24 corrected `test_cpu_eor.c` assertions pass. Every other pre-
existing test in the repository continues to pass unchanged (54
suites total, zero failures, confirmed via a zero-count grep for
`[FAIL]` across the entire `verify` run's own output).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                       | ...
 include/aminds/am_cpu.h              | ...
 src/machine/am_cpu.c                 | ...
 tests/machine/test_cpu_cmpm.c        | ...
 tests/machine/test_cpu_eor.c         | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, `docs/adr/` (no new ADR), or any
pre-R0287 test file other than `test_cpu_eor.c`.

## Result

**PASS.** All acceptance criteria satisfied. `CMPM.B/.W/.L` is
correctly decoded, correctly performs dual-postincrement addressing
with the correct partial-failure behavior, and correctly handles the
same-register edge case. The 24 pre-existing `test_cpu_eor.c`
regression sites were identified and corrected proactively during
Gate 0, not discovered by a failing run. The forty-eighth Release
executed under the CPU Architecture Release Optimization Protocol.
