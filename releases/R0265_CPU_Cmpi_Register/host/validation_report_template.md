# R0265 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-21

## Build

```
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
$ cmake --build build --target test_cpu_cmp
[100%] Built target test_cpu_cmp
```

Clean build, zero warnings.

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU Arithmetic - CMP.L/B/W and CMPI.L/B/W Dn - test suite...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_cmp`'s own 12 new tests pass, all clean on the first run.
Every pre-existing test in the file (and every other suite in the
repository) continues to pass unchanged.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt              | ...
 include/aminds/am_cpu.h     | ...
 src/machine/am_cpu.c        | ...
 tests/machine/test_cpu_cmp.c| ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0265 test file other
than `test_cpu_cmp.c`.

## Result

**PASS.** All acceptance criteria satisfied. `CMPI.B/.W/.L #imm,Dn` is
correctly decoded via its own dedicated opcode (top nibble `0000`),
confirmed non-colliding with the pre-existing, functionally-similar
but encoding-distinct `CMP #imm,Dn` general-opcode-with-immediate-EA
shape. CCR behavior matches ordinary CMP's own formula, reused
verbatim. Zero pre-existing regression tests required updating,
confirmed via an exhaustive collision grep. The twenty-sixth Release
executed under the CPU Architecture Release Optimization Protocol.
