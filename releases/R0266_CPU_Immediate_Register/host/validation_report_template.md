# R0266 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-21

## Build

```
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
$ cmake --build build --target test_cpu_addi test_cpu_subi test_cpu_andi test_cpu_ori test_cpu_eori
[100%] Built target test_cpu_addi
[100%] Built target test_cpu_subi
[100%] Built target test_cpu_andi
[100%] Built target test_cpu_ori
[100%] Built target test_cpu_eori
```

Clean build, zero warnings, including all five new executables.

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU Add Immediate - ADDI.B/W/L Dn - test suite...
=== RESULT: ALL CHECKS PASSED ===
Running CPU Sub Immediate - SUBI.B/W/L Dn - test suite...
=== RESULT: ALL CHECKS PASSED ===
Running CPU And Immediate - ANDI.B/W/L Dn - test suite...
=== RESULT: ALL CHECKS PASSED ===
Running CPU Or Immediate - ORI.B/W/L Dn - test suite...
=== RESULT: ALL CHECKS PASSED ===
Running CPU Eor Immediate - EORI.B/W/L Dn - test suite...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

All 65 new tests across the five new files pass, all clean on the
first run. Every pre-existing test in every other suite continues to
pass unchanged (47 suites total, zero failures).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                | ...
 include/aminds/am_cpu.h       | ...
 src/machine/am_cpu.c          | ...
 tests/machine/test_cpu_addi.c | ... (new file)
 tests/machine/test_cpu_subi.c | ... (new file)
 tests/machine/test_cpu_andi.c | ... (new file)
 tests/machine/test_cpu_ori.c  | ... (new file)
 tests/machine/test_cpu_eori.c | ... (new file)
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0266 test file.

## Result

**PASS.** All acceptance criteria satisfied. `ADDI/SUBI/ANDI/ORI/
EORI.B/.W/.L #imm,Dn` are all correctly decoded via the immediate-
group opcode nibble, reusing CMPI's own proven fetch idiom and each
mnemonic's own already-proven Dn,Dn CCR formula. EORI confirmed as a
genuinely new capability (EOR's own general opcode never accepts an
immediate). Zero pre-existing regression tests required updating,
confirmed via an exhaustive collision grep cross-checked against
observed `verify` behavior. The twenty-seventh Release executed under
the CPU Architecture Release Optimization Protocol.
