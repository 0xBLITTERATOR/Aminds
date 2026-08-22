# R0294 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake -S . -B build
$ cmake --build build --target test_cpu_nbcd
[100%] Built target test_cpu_nbcd
```

Clean build, zero warnings. Reconfigure was required before the new
`test_cpu_nbcd` target existed.

## Canary-Opcode Correction Verification

```
$ cmake --build build --target test_cpu_instruction_cycle test_cpu_exception
[100%] Built target test_cpu_instruction_cycle
[100%] Built target test_cpu_exception
$ ./build/test_cpu_instruction_cycle | grep -A1 UNIMPLEMENTED
  [PASS] a legally-defined but undecoded opcode (TAS.B Dn) returns AM_ERROR_OPCODE_NOT_IMPLEMENTED, not a crash
$ ./build/test_cpu_exception | grep -A1 misdecode_unimplemented
  [PASS] *** TAS.B Dn (a legally-defined-but-undecoded opcode, NOT the reserved ILLEGAL encoding) still returns AM_ERROR_OPCODE_NOT_IMPLEMENTED
```

Both corrected files pass using the new `0x4AC0` canary opcode.

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU Arithmetic - NBCD, Dn and all seven data-alterable memory forms - test suite...
=== Aminds CPU Arithmetic - NBCD, Dn and all seven data-alterable memory forms verification (R0294) ===
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_nbcd`'s own 40 checks pass, clean on the first run. Every
other pre-existing test in the repository continues to pass unchanged
(64 suites total, zero `[FAIL]` lines across the entire `verify` run's
own output, confirmed via grep).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                            | ...
 include/aminds/am_cpu.h                   | ...
 src/machine/am_cpu.c                      | ...
 tests/machine/test_cpu_exception.c        | ...
 tests/machine/test_cpu_instruction_cycle.c| ...
 tests/machine/test_cpu_nbcd.c             | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, `docs/adr/` (no new ADR), or any
OTHER pre-R0294 test file beyond the two canary-opcode corrections.

## Result

**PASS.** All acceptance criteria satisfied. `NBCD` is correctly
decoded and computed across Dn and all seven data-alterable memory
forms. The entire "extend" family (ADDX/SUBX/ABCD/SBCD/NEGX/NBCD) is
now 100% complete. The fifty-fifth Release executed under the CPU
Architecture Release Optimization Protocol.
