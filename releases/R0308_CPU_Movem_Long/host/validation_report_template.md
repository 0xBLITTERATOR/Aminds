# R0308 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Pre-Test-File Sanity Checks

```
$ ./debug_movem_l
ER AI: status=0 d0=0x12345678(expect 0x12345678) pc=0x00000014(expect 0x14)
RE PD: status=0 mem32@1FC=0x12345678(expect 0x12345678) a0=0x00000001FC(expect 0x1FC) pc=0x00000014(expect 0x14)
```

Both the read-direction and write-direction (predecrement, split-
word) mechanisms confirmed correct on the first attempt.

## Build

```
$ cmake --build build --target test_cpu_movem_long
[100%] Built target test_cpu_movem_long
```

Clean build, zero warnings.

## Standalone Test Execution

```
$ ./build/test_cpu_movem_long
=== Aminds CPU MOVEM.L verification (R0308, both directions) ===
...
=== RESULT: ALL CHECKS PASSED ===
```

All 47 checks pass on the first run.

## Full Regression

```
$ cmake --build build --target verify
...
Running CPU MOVEM.L both directions, all fourteen forms - test suite...
=== Aminds CPU MOVEM.L verification (R0308, both directions) ===
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

Every other pre-existing test in the repository continues to pass
unchanged (72 suites total, zero `[FAIL]` lines across the entire
`verify` run's own output, confirmed via grep).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                      | ...
 include/aminds/am_cpu.h             | ...
 src/machine/am_cpu.c                | ...
 tests/machine/test_cpu_movem_long.c | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, `docs/adr/` (no new ADR), or any
pre-R0308 test file.

## Result

**PASS.** All acceptance criteria satisfied. `MOVEM.L`, both
directions, is correctly decoded and wired across all fourteen
in-scope addressing forms, with predecrement's own split-word write
ordering independently verified via a targeted boundary test. With
this Release, MOVEM reaches its own complete scope: both sizes, both
directions, every legal addressing form. The sixty-ninth Release
executed under the CPU Architecture Release Optimization Protocol.
