# R0242 — Host-Side Validation Report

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

`test_cpu_pea` — new suite, 42 checks across 25 tests, all passing on
the first build/test run. Zero test-authoring bugs despite this
Release's own genuinely new push-failure class.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                | ...
 include/aminds/am_cpu.h       | ...
 src/machine/am_cpu.c          | ...
 tests/machine/test_cpu_pea.c  | ... (new file)
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0242 test file.

## Result

**PASS.** All acceptance criteria satisfied. `PEA <ea>` is correctly
decoded across all seven valid control addressing submodes, correctly
pushing the computed address onto A7's own current stack with the
exact same discipline BSR's own R0022 push established, confirmed to
touch NO CCR bit at all. This Release is the union of two
already-proven mechanisms (LEA's own R0241, BSR's own R0022) and the
third Release executed under the CPU Architecture Release
Optimization Protocol.
