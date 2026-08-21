# R0241 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-21

## Build

```
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
```

Clean build, zero warnings.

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

`test_cpu_lea` — new suite, 45 checks across 27 tests, all passing on
the first build/test run. Zero test-authoring bugs despite opening an
entirely new instruction family.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                | ...
 include/aminds/am_cpu.h       | ...
 src/machine/am_cpu.c          | ...
 tests/machine/test_cpu_lea.c  | ... (new file)
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0241 test file.

## Result

**PASS.** All acceptance criteria satisfied. `LEA <ea>,An` is correctly
decoded across all seven valid control addressing submodes, confirmed
to touch NO CCR bit at all and NO destination Memory access. This is
the first genuinely new instruction family opened since ADDQ/SUBQ at
R0225, and the second Release executed under the CPU Architecture
Release Optimization Protocol.
