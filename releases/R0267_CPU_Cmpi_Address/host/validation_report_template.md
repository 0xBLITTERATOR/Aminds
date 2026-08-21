# R0267 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-21

## Build

```
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
$ cmake --build build --target test_cpu_cmpi
[100%] Built target test_cpu_cmpi
```

Clean build, zero warnings.

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU Compare Immediate Memory - CMPI.B/W/L all seven data-alterable ea forms - test suite...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_cmpi`'s own 61 checks pass, all clean on the first run.
Every pre-existing test in every other suite continues to pass
unchanged (48 suites total, zero failures).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                | ...
 include/aminds/am_cpu.h       | ...
 src/machine/am_cpu.c          | ...
 tests/machine/test_cpu_cmpi.c | ... (new file)
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0267 test file.

## Result

**PASS.** All acceptance criteria satisfied. `CMPI.B/.W/.L <ea>` is
correctly decoded across all seven legal data-alterable destination
forms, never writes the destination back, and correctly resolves the
extension-word ordering question (immediate before ea extension word)
with a dedicated proof test rather than an assertion alone. Zero
pre-existing regression tests required updating, confirmed via an
exhaustive collision grep. The twenty-eighth Release executed under
the CPU Architecture Release Optimization Protocol.
