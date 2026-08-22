# R0316 — Host-Side Validation Report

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
$ ./build/test_cpu_address_error_shift_rotate
=== Aminds CPU Address Error data-access verification (R0316, shift/rotate slice) ===
...
=== RESULT: ALL CHECKS PASSED ===
```

All 17 checks pass on the first run.

## Full Regression (final)

```
$ cmake --build build --target verify
...
Running CPU Address Error, data access - shift/rotate slice - test suite...
=== RESULT: ALL CHECKS PASSED ===
...
[100%] Built target verify
```

80 suites total, zero `[FAIL]` lines.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                                            | ...
 src/machine/am_cpu.c                                      | ...
 tests/machine/test_cpu_address_error_shift_rotate.c         | ...
```

Confirmed: no changes to `include/aminds/am_cpu.h`,
`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, or
any pre-R0316 test file.

## Result

**PASS.** The seventy-seventh Release executed under the CPU
Architecture Release Optimization Protocol.
