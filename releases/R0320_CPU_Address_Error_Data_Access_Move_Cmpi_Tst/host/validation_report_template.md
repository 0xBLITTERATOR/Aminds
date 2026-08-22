# R0320 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
```

Clean build, zero warnings.

## Immediate Full-Regression Check (Before Writing New Tests)

```
$ cmake --build build --target verify
...
[100%] Built target verify
```

Zero `[FAIL]` lines.

## Standalone Test Execution

```
$ ./build/test_cpu_address_error_move_cmpi_tst
=== Aminds CPU Address Error data-access verification (R0320, MOVE/CMPI/TST slice) ===
...
=== RESULT: ALL CHECKS PASSED ===
```

All 15 checks pass on the first run.

## Full Regression (final)

```
$ cmake --build build --target verify
...
Running CPU Address Error, data access - MOVE/CMPI/TST slice - test suite...
=== RESULT: ALL CHECKS PASSED ===
...
[100%] Built target verify
```

84 suites total, zero `[FAIL]` lines.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                                              | ...
 src/machine/am_cpu.c                                        | ...
 tests/machine/test_cpu_address_error_move_cmpi_tst.c          | ...
```

Confirmed: no changes to `include/aminds/am_cpu.h`,
`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, or
any pre-R0320 test file.

## Result

**PASS.** The eighty-first Release executed under the CPU Architecture
Release Optimization Protocol. MOVE's own data-access alignment
coverage is now 100% complete.
