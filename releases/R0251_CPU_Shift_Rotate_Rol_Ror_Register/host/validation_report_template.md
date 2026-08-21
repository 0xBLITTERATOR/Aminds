# R0251 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-21

## Build

```
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
```

Clean build, zero warnings.

## Formula Verification (before any test was written)

```
$ gcc -O2 -Wall -o verify_rol_ror_r verify_rol_ror_r.c && ./verify_rol_ror_r
Total checks: 1152, Failures: 0
```

1152-case numeric cross-check of the ROL/ROR register-count closed-form
formulas against a reference that performs a LITERAL one-bit-at-a-time
rotation `orig_shift` times (NOT pre-reduced modulo 32 in the
reference itself) - positively confirming the periodicity assumption
the closed-form formula depends on, across all 64 possible
`orig_shift` values × 9 representative 32-bit operand patterns × both
directions. Zero mismatches.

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

Two extended suites — `test_cpu_rol` (25 new checks, 43 total) and
`test_cpu_ror` (25 new checks, 43 total) — 50 new checks total, all
passing on the first build/test run. Zero test-authoring bugs, despite
this Release introducing the most structurally different branch shape
of any register-count Shift/Rotate Release so far.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                | ...
 include/aminds/am_cpu.h       | ...
 src/machine/am_cpu.c          | ...
 tests/machine/test_cpu_rol.c  | ...
 tests/machine/test_cpu_ror.c  | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0251 test file other
than `test_cpu_rol.c`/`test_cpu_ror.c` themselves.

## Result

**PASS.** All acceptance criteria satisfied. `ROL.L`/`ROR.L Dx,Dy`
(register-count form) are correctly decoded, confirming the genuinely
different two-way branch architecture (vs. the three-way branch
ASL/ASR/LSL/LSR share) and the subtle `orig_shift == 0` vs.
`orig_shift == 32` divergence in `C` despite an identical destination
value in both cases. Given its own dedicated scope, per the Release
Optimization Protocol, since R0250's own Gate 0 had already flagged
this genuinely different architecture in advance - the twelfth Release
executed under that Protocol.
