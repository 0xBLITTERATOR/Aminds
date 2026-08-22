# R0311 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake --build build --target test_cpu_address_error_data
[100%] Built target test_cpu_address_error_data
```

Clean build, zero warnings.

## Standalone Test Execution

```
$ ./build/test_cpu_address_error_data
=== Aminds CPU Address Error data-access verification (R0311, MOVE AI slice) ===
...
=== RESULT: ALL CHECKS PASSED ===
```

All 22 checks pass on the first run.

## Immediate Full-Regression Check (Before Writing New Tests)

```
$ cmake --build build --target verify
...
[100%] Built target verify
```

Zero `[FAIL]` lines. Unlike R0310 (which surfaced two pre-existing
regressions from newly-enforced instruction-fetch alignment), no
pre-existing test relied on an odd data address for any of the four
converted handlers — no correction was required.

## Full Regression (final)

```
$ cmake --build build --target verify
...
Running CPU Address Error, data access - MOVE AI slice - test suite...
=== Aminds CPU Address Error data-access verification (R0311, MOVE AI slice) ===
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

Every other pre-existing test in the repository continues to pass
unchanged (75 suites total, zero `[FAIL]` lines across the entire
`verify` run's own output, confirmed via grep).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                                                    | ...
 docs/adr/0011-data-access-alignment-wrapper-layer.md               | ...
 src/machine/am_cpu.c                                               | ...
 tests/machine/test_cpu_address_error_data.c                        | ...
```

Confirmed: no changes to `include/aminds/am_cpu.h`,
`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or any pre-R0311 test file. The four new wrapper
functions are file-local `static` — no header changes were needed.

## Result

**PASS.** All acceptance criteria satisfied. Address Error correctly
traps on an odd data-access address for all four converted MOVE
handlers, with zero regressions. The seventy-second Release executed
under the CPU Architecture Release Optimization Protocol, and the
second consecutive Release to introduce a new ADR.
