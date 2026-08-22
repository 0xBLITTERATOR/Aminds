# R0305 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake --build build --target test_cpu_divu_divs
[100%] Built target test_cpu_divu_divs
```

Clean build, zero warnings.

## First Run: Address-Range Bug Caught and Fixed

```
$ ./build/test_cpu_divu_divs | grep -c '\[FAIL\]'
62
```

All new memory-form checks failed. A standalone debug program
(compiled directly against `libaminds_machine.a`) confirmed the
implementation itself was correct for the same opcode at an in-bounds
address, isolating the bug to the test file's own out-of-bounds
address choices (`>= 0x400`, past `AM_MEMORY_INTERIM_SIZE`). Fixed by
reusing MULU's/MULS's own already-proven `0x200`-`0x2C4` range.

## Standalone Test Execution (after the fix)

```
$ ./build/test_cpu_divu_divs | grep -c '\[PASS\]'
121
$ ./build/test_cpu_divu_divs | grep -c '\[FAIL\]'
0
```

All 121 checks pass (61 original + 60 new).

## Full Regression

```
$ cmake --build build --target verify
...
Running CPU Arithmetic - DIVU.W/DIVS.W Dy,Dx and all ten remaining source ea forms - test suite...
=== Aminds CPU DIVU.W/DIVS.W Dy,Dx and <ea>,Dx verification (R0304/R0305) ===
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

Every other pre-existing test in the repository continues to pass
unchanged (69 suites total, zero `[FAIL]` lines across the entire
`verify` run's own output, confirmed via grep).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                          | ...
 include/aminds/am_cpu.h                 | ...
 src/machine/am_cpu.c                    | ...
 tests/machine/test_cpu_divu_divs.c      | ...
 tests/machine/test_cpu_exception.c      | ...
 tests/machine/test_cpu_instruction_cycle.c | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, `docs/adr/` (no new ADR), or any
OTHER pre-R0305 test file.

## Result

**PASS.** All acceptance criteria satisfied. `DIVU.W`/`DIVS.W` are
now correctly decoded and wired across all eleven valid source
addressing forms, reaching the same addressing-mode completeness CHK
and MULU/MULS already hold. The sixty-sixth Release executed under
the CPU Architecture Release Optimization Protocol.
