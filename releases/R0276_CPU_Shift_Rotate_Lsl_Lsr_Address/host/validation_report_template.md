# R0276 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
$ cmake --build build --target test_cpu_lsl
[100%] Built target test_cpu_lsl
$ cmake --build build --target test_cpu_lsr
[100%] Built target test_cpu_lsr
```

Clean build, zero warnings.

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU Shift/Rotate - LSL.L/B/W quick-count and register-count,Dn, plus LSL.W ea - test suite...
=== RESULT: ALL CHECKS PASSED ===
...
Running CPU Shift/Rotate - LSR.L/B/W quick-count and register-count,Dn, plus LSR.W ea - test suite...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_lsl`'s own 13 and `test_cpu_lsr`'s own 14 new tests pass,
all clean on the first run. Every pre-existing test in both files
(and every other suite in the repository) continues to pass unchanged
(48 suites total, zero failures).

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
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0276 test file other
than `test_cpu_lsl.c` and `test_cpu_lsr.c`.

## Result

**PASS.** All acceptance criteria satisfied. `LSL.W <ea>` and
`LSR.W <ea>` are correctly decoded across all seven legal data-
alterable destination forms, genuinely write the computed shift
result back to the destination, reuse ASL's/ASR's own R0275 proven
extension-word ordering and read-modify-write idiom combined with
LSL's/LSR's own already-proven V-always-clear CCR formula. Zero
pre-existing regression tests required updating, confirmed via an
exhaustive collision grep. The thirty-seventh Release executed under
the CPU Architecture Release Optimization Protocol.
