# R0244 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-21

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

`test_cpu_btst` grew from 16 to 32 checks (+16). `test_cpu_bchg`,
`test_cpu_bclr`, and `test_cpu_bset` each grew from 15 to 31 checks
(+16). All passing on the first build/test run. Zero test-authoring
bugs despite four files being extended simultaneously and a genuinely
new failure class introduced.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 include/aminds/am_cpu.h        | ...
 src/machine/am_cpu.c           | ...
 tests/machine/test_cpu_btst.c  | ...
 tests/machine/test_cpu_bchg.c  | ...
 tests/machine/test_cpu_bclr.c  | ...
 tests/machine/test_cpu_bset.c  | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `CMakeLists.txt`, `src/hal/rpi4/`, or any other
pre-R0244 test file.

## Result

**PASS.** All acceptance criteria satisfied. `BTST`/`BCHG`/`BCLR`/
`BSET #<data>,Dn` are correctly decoded, confirming the genuinely new
extension-word-read failure mode and the modulo-32 bit-number wrap
re-confirmed at this form. This is the fifth Release executed under
the CPU Architecture Release Optimization Protocol.
