# R0264 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-21

## Build

```
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
$ cmake --build build --target test_cpu_clr test_cpu_not
[100%] Built target test_cpu_clr
[100%] Built target test_cpu_not
```

Clean build, zero warnings.

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU Register-Direct and Memory-Form - CLR.B/W/L Dn and all seven data-alterable ea forms - test suite...
=== RESULT: ALL CHECKS PASSED ===
Running CPU Register-Direct and Memory-Form - NOT.B/W/L Dn and all seven data-alterable ea forms - test suite...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_clr`'s and `test_cpu_not`'s own 20 new tests each pass, all
clean on the first run. Every pre-existing test in both files (and
every other suite in the repository) continues to pass unchanged.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt              | ...
 include/aminds/am_cpu.h     | ...
 src/machine/am_cpu.c        | ...
 tests/machine/test_cpu_clr.c| ...
 tests/machine/test_cpu_not.c| ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0264 test file other
than `test_cpu_clr.c`/`test_cpu_not.c`.

## Result

**PASS.** All acceptance criteria satisfied. `CLR.B/.W/.L <ea>` and
`NOT.B/.W/.L <ea>` are correctly decoded across all seven legal
data-alterable destination forms, with CCR behavior identical to the
already-implemented Dn forms. CLR's own memory destination performs a
genuine, discarded read before the write, deliberately matching real
MC68000 microcode behavior over Musashi's own simplified bare-write
handlers — a documented, deliberate Historical-Accuracy choice, with
its own black-box testability limitation stated explicitly rather than
overclaimed. Zero pre-existing regression tests required updating,
confirmed via an exhaustive collision grep. The twenty-fifth Release
executed under the CPU Architecture Release Optimization Protocol.
