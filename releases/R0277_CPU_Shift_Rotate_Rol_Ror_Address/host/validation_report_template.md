# R0277 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
$ cmake --build build --target test_cpu_rol
[100%] Built target test_cpu_rol
$ cmake --build build --target test_cpu_ror
[100%] Built target test_cpu_ror
```

Clean build, zero warnings.

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU Shift/Rotate - ROL.L/B/W quick-count and register-count,Dn, plus ROL.W ea - test suite...
=== RESULT: ALL CHECKS PASSED ===
...
Running CPU Shift/Rotate - ROR.L/B/W quick-count and register-count,Dn, plus ROR.W ea - test suite...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_rol`'s and `test_cpu_ror`'s own 14 new tests each pass, all
clean on the first run. Every pre-existing test in both files (and
every other suite in the repository) continues to pass unchanged (48
suites total, zero failures).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                | ...
 include/aminds/am_cpu.h       | ...
 src/machine/am_cpu.c          | ...
 tests/machine/test_cpu_rol.c  | ...
 tests/machine/test_cpu_ror.c  | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0277 test file other
than `test_cpu_rol.c` and `test_cpu_ror.c`.

## Result

**PASS.** All acceptance criteria satisfied. `ROL.W <ea>` and
`ROR.W <ea>` are correctly decoded across all seven legal data-
alterable destination forms, genuinely write the computed rotate
result back to the destination, reuse R0275's own proven opcode
sub-format and read-modify-write idiom combined with ROL's/ROR's own
already-proven X-deliberately-untouched CCR formula. Zero
pre-existing regression tests required updating, confirmed via an
exhaustive collision grep. The thirty-eighth Release executed under
the CPU Architecture Release Optimization Protocol.
