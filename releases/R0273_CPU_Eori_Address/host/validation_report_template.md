# R0273 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-21

## Build

```
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
$ cmake --build build --target test_cpu_eori
[100%] Built target test_cpu_eori
```

Clean build, zero warnings.

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU Eor Immediate - EORI.B/W/L Dn, #imm,CCR, and all seven data-alterable ea forms - test suite...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_eori`'s own 19 new tests pass, all clean on the first run.
Every pre-existing test in the file (and every other suite in the
repository) continues to pass unchanged (48 suites total, zero
failures).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                 | ...
 include/aminds/am_cpu.h        | ...
 src/machine/am_cpu.c           | ...
 tests/machine/test_cpu_eori.c  | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0273 test file other
than `test_cpu_eori.c`.

## Result

**PASS.** All acceptance criteria satisfied. `EORI.B/.W/.L <ea>` is
correctly decoded across all seven legal data-alterable destination
forms, genuinely writes the computed XOR result back to the
destination, reuses CMPI's own proven extension-word ordering combined
with EOR's own memory-destination read-modify-write idiom and EORI's
own already-proven "V/C unconditionally cleared, X untouched" CCR
formula. Zero pre-existing regression tests required updating,
confirmed via an exhaustive collision grep. The thirty-fourth Release
executed under the CPU Architecture Release Optimization Protocol,
and the closing Release of the five-mnemonic (ADDI/SUBI/ANDI/ORI/
EORI) immediate memory-form effort first opened at R0269.
