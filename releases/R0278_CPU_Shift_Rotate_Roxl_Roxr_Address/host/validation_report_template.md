# R0278 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
$ cmake --build build --target test_cpu_roxl
[100%] Built target test_cpu_roxl
$ cmake --build build --target test_cpu_roxr
[100%] Built target test_cpu_roxr
```

Clean build, zero warnings.

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU Shift/Rotate - ROXL.L/B/W quick-count and register-count,Dn, plus ROXL.W ea - test suite...
=== RESULT: ALL CHECKS PASSED ===
...
Running CPU Shift/Rotate - ROXR.L/B/W quick-count and register-count,Dn, plus ROXR.W ea - test suite...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_roxl`'s and `test_cpu_roxr`'s own 15 new tests each pass,
all clean on the first run. Every pre-existing test in both files
(and every other suite in the repository) continues to pass unchanged
(48 suites total, zero failures).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                 | ...
 include/aminds/am_cpu.h        | ...
 src/machine/am_cpu.c           | ...
 tests/machine/test_cpu_roxl.c  | ...
 tests/machine/test_cpu_roxr.c  | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0278 test file other
than `test_cpu_roxl.c` and `test_cpu_roxr.c`.

## Result

**PASS.** All acceptance criteria satisfied. `ROXL.W <ea>` and
`ROXR.W <ea>` are correctly decoded across all seven legal data-
alterable destination forms, genuinely write the computed rotate-
through-extend result back to the destination, reuse R0275's own
proven opcode sub-format and read-modify-write idiom combined with
ROXL's/ROXR's own already-proven dual input/output X-handling CCR
formula. Zero pre-existing regression tests required updating,
confirmed via an exhaustive collision grep. The thirty-ninth Release
executed under the CPU Architecture Release Optimization Protocol,
and the closing Release of the eight-mnemonic Shift/Rotate memory-
form family first opened at R0275.
