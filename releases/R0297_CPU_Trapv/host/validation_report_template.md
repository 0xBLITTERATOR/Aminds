# R0297 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake -S . -B build
$ cmake --build build --target test_cpu_trapv
[100%] Built target test_cpu_trapv
```

Clean build, zero warnings. Reconfigure was required before the new
`test_cpu_trapv` target existed.

## Canary-Opcode Correction Verification

```
$ cmake --build build --target test_cpu_instruction_cycle test_cpu_exception
[100%] Built target test_cpu_instruction_cycle
[100%] Built target test_cpu_exception
$ ./build/test_cpu_instruction_cycle | grep -A1 UNIMPLEMENTED
  [PASS] a legally-defined but undecoded opcode (STOP) returns AM_ERROR_OPCODE_NOT_IMPLEMENTED, not a crash
$ ./build/test_cpu_exception | grep -A1 misdecode_unimplemented
  [PASS] *** STOP (a legally-defined-but-undecoded opcode, NOT the reserved ILLEGAL encoding) still returns AM_ERROR_OPCODE_NOT_IMPLEMENTED
```

Both corrected files pass using the new `0x4E72` canary opcode.

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU TRAPV - test suite...
=== Aminds CPU TRAPV verification (R0297) ===
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_trapv`'s own 13 checks pass, clean on the first run. Every
other pre-existing test in the repository continues to pass unchanged
(67 suites total, zero `[FAIL]` lines across the entire `verify` run's
own output, confirmed via grep).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                            | ...
 include/aminds/am_cpu.h                   | ...
 src/machine/am_cpu.c                      | ...
 tests/machine/test_cpu_exception.c        | ...
 tests/machine/test_cpu_instruction_cycle.c| ...
 tests/machine/test_cpu_trapv.c            | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, `docs/adr/` (no new ADR), or any
OTHER pre-R0297 test file beyond the two canary-opcode corrections.

## Result

**PASS.** All acceptance criteria satisfied. `TRAPV` is correctly
decoded, correctly a no-op when `V` is clear, and correctly reuses
`am_cpu_raise_exception` (vector 7) when `V` is set, with the pushed
frame's own contents directly verified. The fifty-eighth Release
executed under the CPU Architecture Release Optimization Protocol.
