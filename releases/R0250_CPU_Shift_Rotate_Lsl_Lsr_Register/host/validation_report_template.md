# R0250 — Host-Side Validation Report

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
$ gcc -O2 -Wall -o verify_lsl_lsr_r verify_lsl_lsr_r.c && ./verify_lsl_lsr_r
Total checks: 1152, Failures: 0
```

1152-case numeric cross-check of the LSL/LSR register-count closed-form
formulas against an independently-coded bit-by-bit reference
implementation (all 64 possible count values × 9 representative
32-bit operand patterns × both directions). Zero mismatches.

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

Two extended suites — `test_cpu_lsl` (23 new checks, 42 total) and
`test_cpu_lsr` (23 new checks, 43 total) — 46 new checks total, all
passing on the first build/test run. Zero test-authoring bugs.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                | ...
 include/aminds/am_cpu.h       | ...
 src/machine/am_cpu.c          | ...
 tests/machine/test_cpu_lsl.c  | ...
 tests/machine/test_cpu_lsr.c  | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0250 test file other
than `test_cpu_lsl.c`/`test_cpu_lsr.c` themselves.

## Result

**PASS.** All acceptance criteria satisfied. `LSL.L`/`LSR.L Dx,Dy`
(register-count form) are correctly decoded, confirming the same
three-way branch shape ASL/ASR established transfers correctly (with V
always clear in every branch for both mnemonics, and LSR's own
`count >= 32` behavior genuinely diverging from ASR's own sign-
persistent shape). Batched together per the Release Optimization
Protocol's own "batch aggressively once a pattern is proven" guidance
— the eleventh Release executed under that Protocol — while the
remaining four register-count mnemonics (ROL/ROR, ROXL/ROXR) were
deliberately deferred after this Release's own Gate 0 confirmed they
use a genuinely different branch architecture.
