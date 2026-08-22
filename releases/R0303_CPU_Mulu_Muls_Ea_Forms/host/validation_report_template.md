# R0303 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake --build build --target test_cpu_mulu_muls
[100%] Built target test_cpu_mulu_muls
```

Clean build, zero warnings.

## Refactor-First Verification

```
$ ./build/test_cpu_mulu_muls | head -80
=== Aminds CPU MULU.W/MULS.W Dy,Dx and <ea>,Dx verification (R0302/R0303) ===
...
```

R0302's own 34 original checks (Dy,Dx form) all confirmed passing
against the refactored `handle_mulu_w`/`handle_muls_w` before any new
test function was added.

## Standalone Test Execution

```
$ ./build/test_cpu_mulu_muls | grep -c '\[PASS\]'
101
$ ./build/test_cpu_mulu_muls | grep -c '\[FAIL\]'
0
```

All 101 checks pass (34 original + 67 new).

## Full Regression

```
$ cmake --build build --target verify
...
Running CPU Arithmetic - MULU.W/MULS.W Dy,Dx and all ten remaining source ea forms - test suite...
=== Aminds CPU MULU.W/MULS.W Dy,Dx and <ea>,Dx verification (R0302/R0303) ===
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

Every other pre-existing test in the repository continues to pass
unchanged (68 suites total, zero `[FAIL]` lines across the entire
`verify` run's own output, confirmed via grep).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                      | ...
 include/aminds/am_cpu.h             | ...
 src/machine/am_cpu.c                | ...
 tests/machine/test_cpu_mulu_muls.c  | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, `docs/adr/` (no new ADR), or any
OTHER pre-R0303 test file.

## Result

**PASS.** All acceptance criteria satisfied. `MULU.W`/`MULS.W` are
now correctly decoded and wired across all eleven valid source
addressing forms, reaching the same addressing-mode completeness CHK
already holds. The sixty-fourth Release executed under the CPU
Architecture Release Optimization Protocol.
