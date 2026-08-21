# R0249 — Host-Side Validation Report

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
$ gcc -O2 -Wall -o verify_asl_asr_r verify_asl_asr_r.c && ./verify_asl_asr_r
Total checks: 1152, Failures: 0
```

1152-case numeric cross-check of the ASL/ASR register-count closed-form
formulas against an independently-coded bit-by-bit reference
implementation (all 64 possible count values × 9 representative
32-bit operand patterns × both directions). Zero mismatches -
specifically covers the two genuinely new branches (`count == 0`,
`count >= 32`) the quick-count form's own fixed 1-8 field never
exercises.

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

Two extended suites — `test_cpu_asl` (30 new checks, 51 total) and
`test_cpu_asr` (30 new checks, 48 total) — 60 new checks total, all
passing on the first build/test run. Zero test-authoring bugs.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                | ...
 include/aminds/am_cpu.h       | ...
 src/machine/am_cpu.c          | ...
 tests/machine/test_cpu_asl.c  | ...
 tests/machine/test_cpu_asr.c  | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0249 test file other
than `test_cpu_asl.c`/`test_cpu_asr.c` themselves.

## Result

**PASS.** All acceptance criteria satisfied. `ASL.L`/`ASR.L Dx,Dy`
(register-count form) are correctly decoded, confirming the genuinely
new three-way branch on the count (`count == 0`: destination
unchanged, `X` untouched; `1 <= count < 32`: quick-count formulas
reused; `count >= 32`: result collapses, with ASL's own `C`/`X`
depending on `count == 32` exactly while ASR's own `C`/`X` depend only
on the sign bit). Scoped conservatively to ASL/ASR only, per the
Release Optimization Protocol's own guidance for genuinely new
architecture — the tenth Release executed under that Protocol.
