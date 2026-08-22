# R0302 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake -S . -B build
$ cmake --build build --target test_cpu_mulu_muls
[100%] Built target test_cpu_mulu_muls
```

Clean build, zero warnings. Reconfigure was required before the new
`test_cpu_mulu_muls` target existed.

## Standalone Test Execution

```
$ ./build/test_cpu_mulu_muls
=== Aminds CPU MULU.W Dy,Dx / MULS.W Dy,Dx verification (R0302) ===
...
=== RESULT: ALL CHECKS PASSED ===
```

All 34 checks pass.

## Canary-Opcode Correction Verification

```
$ cmake --build build --target test_cpu_and
$ ./build/test_cpu_and | grep -c '\[FAIL\]'
0
```

All 49 corrected sites in `test_cpu_and.c` pass using the real
`MULU.W D0,D0` result.

## Full Regression

```
$ cmake --build build --target verify
...
Running CPU Arithmetic - MULU.W/MULS.W Dy,Dx - test suite...
=== Aminds CPU MULU.W Dy,Dx / MULS.W Dy,Dx verification (R0302) ===
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_mulu_muls`'s own 34 checks pass. Every other pre-existing
test in the repository continues to pass unchanged (71 suites total,
zero `[FAIL]` lines across the entire `verify` run's own output,
confirmed via grep), including the 49-site correction in
`test_cpu_and.c`.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                      | ...
 include/aminds/am_cpu.h             | ...
 src/machine/am_cpu.c                | ...
 tests/machine/test_cpu_and.c        | ...
 tests/machine/test_cpu_mulu_muls.c  | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, `docs/adr/` (no new ADR), or any
OTHER pre-R0302 test file beyond the intentional `test_cpu_and.c`
correction.

## Result

**PASS.** All acceptance criteria satisfied. `MULU.W Dy,Dx` and
`MULS.W Dy,Dx` are correctly decoded and wired, with N/Z correctly
computed, V/C unconditionally cleared even at each mnemonic's own
widest-magnitude operand pair, and X confirmed unaffected. The
sixty-third Release executed under the CPU Architecture Release
Optimization Protocol.
