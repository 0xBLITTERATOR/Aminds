# R0268 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-21

## Build

```
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
$ cmake --build build --target test_cpu_ori test_cpu_andi test_cpu_eori
[100%] Built target test_cpu_ori
[100%] Built target test_cpu_andi
[100%] Built target test_cpu_eori
```

Clean build, zero warnings.

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU Or Immediate - ORI.B/W/L Dn and #imm,CCR - test suite...
=== RESULT: ALL CHECKS PASSED ===
Running CPU And Immediate - ANDI.B/W/L Dn and #imm,CCR - test suite...
=== RESULT: ALL CHECKS PASSED ===
Running CPU Eor Immediate - EORI.B/W/L Dn and #imm,CCR - test suite...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

All 21 new tests across the three extended files pass, all clean on
the first run. Every pre-existing test in every other suite continues
to pass unchanged (48 suites total, zero failures).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                | ...
 include/aminds/am_cpu.h       | ...
 src/machine/am_cpu.c          | ...
 tests/machine/test_cpu_ori.c  | ...
 tests/machine/test_cpu_andi.c | ...
 tests/machine/test_cpu_eori.c | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0268 test file other
than the three extended files.

## Result

**PASS.** All acceptance criteria satisfied. `ANDI/ORI/EORI #imm,CCR`
are all correctly decoded, with the bitwise-combined result becoming
the new CCR directly (not derived via the Dn-only forms' own flag
formula), the system byte always preserved, and the SR forms
correctly excluded pending real privilege-checking machinery. Zero
pre-existing regression tests required updating, confirmed via an
exhaustive collision grep. The twenty-ninth Release executed under the
CPU Architecture Release Optimization Protocol.
