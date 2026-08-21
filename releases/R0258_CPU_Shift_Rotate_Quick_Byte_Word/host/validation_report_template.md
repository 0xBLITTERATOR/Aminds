# R0258 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-21

## Pre-Implementation Numerical Verification

```
$ gcc -Wall -Wextra -o verify_shift_bw verify_shift_bw.c && ./verify_shift_bw
Total cases: 2304, mismatches: 0
```

(2 mismatch rounds fixed before this clean run: first a bug in the
reference harness's own V-flag check, then the genuine ASL.B
width==data==8 undefined-behavior hazard in the closed-form formula
itself, resolved against Musashi's own `asl,8,s,.` reference handler.
Scratch file deleted after use, per established discipline.)

## Build

```
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
```

Clean build, zero warnings.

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

All eight extended Shift/Rotate suites — 143 new checks across 106 new
tests total — passing. Two of my own test-authoring arithmetic errors
(wrong hand-computed expected values, not handler defects) were caught
by `[FAIL]` output on the first run of `test_cpu_asr` and
`test_cpu_roxl` respectively, and corrected before this final clean
run.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                 | ...
 include/aminds/am_cpu.h        | ...
 src/machine/am_cpu.c           | ...
 tests/machine/test_cpu_asl.c   | ...
 tests/machine/test_cpu_asr.c   | ...
 tests/machine/test_cpu_lsl.c   | ...
 tests/machine/test_cpu_lsr.c   | ...
 tests/machine/test_cpu_rol.c   | ...
 tests/machine/test_cpu_ror.c   | ...
 tests/machine/test_cpu_roxl.c  | ...
 tests/machine/test_cpu_roxr.c  | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0258 test file other
than the eight Shift/Rotate files themselves.

## Result

**PASS.** All acceptance criteria satisfied. `ASL/ASR/LSL/LSR/ROL/ROR/
ROXL/ROXR .B/.W #<data>,Dn` are correctly decoded and computed at both
new sizes, including the genuinely new ASL.B width==data==8 boundary
(a real C-level undefined-behavior hazard, found via numerical
pre-verification and resolved against Musashi's own reference source
before any handler code was committed) and the corresponding ROL/ROR
(value no-op, C freshly recomputed) and ROXL/ROXR (not a no-op at
all) boundary distinctions at the same width. The nineteenth Release
executed under the CPU Architecture Release Optimization Protocol.
