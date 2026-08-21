# R0259 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-21

## Pre-Implementation Numerical Verification

```
$ gcc -Wall -Wextra -o verify_shift_reg_bw verify_shift_reg_bw.c && ./verify_shift_reg_bw
Total cases: 5472, mismatches: 0
```

Zero mismatches on the first run — no formula required correction,
unlike R0258's own ASL.B width-boundary UB fix. Scratch file deleted
after use, per established discipline.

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

All eight extended Shift/Rotate suites — 286 new checks across 121 new
tests total — passing on the first run, all eight files, zero fixes
needed.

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
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0259 test file other
than the eight Shift/Rotate files themselves.

## Result

**PASS.** All acceptance criteria satisfied. `ASL/ASR/LSL/LSR/ROL/ROR/
ROXL/ROXR .B/.W Dx,Dy` are correctly decoded and computed at both new
sizes, including every mnemonic's own width-boundary behavior at the
narrower widths — re-derived and cross-checked against Musashi's own
reference source rather than assumed to mirror R0258's own
quick-count findings. **With this freeze, the Dn-destination
Shift/Rotate encoding grid (8 mnemonics × 2 count forms × 3 sizes) is
complete in its entirety.** The twentieth Release executed under the
CPU Architecture Release Optimization Protocol.
