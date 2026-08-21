# R0262 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-21

## Build

```
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
$ cmake --build build --target test_cpu_adda test_cpu_suba
[100%] Built target test_cpu_adda
[100%] Built target test_cpu_suba
```

Clean build, zero warnings, including both new executables.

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

New `test_cpu_adda` (95 checks, first run clean) and `test_cpu_suba`
(95 checks, one own arithmetic slip caught and fixed) both pass.
`test_cpu_add`'s own 25 updated tests and `test_cpu_sub`'s own 25
updated tests both pass, confirming ADDA's/SUBA's own real effect.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                  | ...
 include/aminds/am_cpu.h         | ...
 src/machine/am_cpu.c            | ...
 tests/machine/test_cpu_add.c    | ...
 tests/machine/test_cpu_sub.c    | ...
 tests/machine/test_cpu_adda.c   | ... (new file)
 tests/machine/test_cpu_suba.c   | ... (new file)
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0262 test file other
than `test_cpu_add.c`'s/`test_cpu_sub.c`'s own 25 identified updates
each.

## Result

**PASS.** All acceptance criteria satisfied. `ADDA.W/.L <ea>,An` and
`SUBA.W/.L <ea>,An` are correctly decoded across all twelve legal
source addressing forms each, touch no CCR flags, sign-extend only the
source operand at `.W`, and correctly resolve the same-register
source/destination postincrement ordering question against Musashi's
own real-hardware evaluation order. Fifty pre-existing regression
tests correctly updated across two files (recovering from an initial
partial view caused by the `verify` target's own chained-command
early-exit behavior). The twenty-third Release executed under the CPU
Architecture Release Optimization Protocol.
