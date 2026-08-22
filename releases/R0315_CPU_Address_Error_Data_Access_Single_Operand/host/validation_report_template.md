# R0315 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Script Fix Check (Scratch Copy, CLR Only)

```
$ python3 convert_wrapper.py am_cpu_test_clr.c handle_clr_
Functions touched: 14
Call sites converted: 28
```

Hand-inspected `handle_clr_w_ai`'s own multi-line-comment call site -
converted correctly.

## Regression Scan (R0311-R0314's Own Families)

A dedicated re-scan of MOVE/ADD/SUB/AND/OR/ADDI/SUBI/ANDI/ORI/EORI
found zero remaining unconverted computed-address call sites.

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
$ ./build/test_cpu_address_error_single_operand
=== Aminds CPU Address Error data-access verification (R0315, single-operand slice) ===
...
=== RESULT: ALL CHECKS PASSED ===
```

All 18 checks pass on the first run.

## Full Regression (final)

```
$ cmake --build build --target verify
...
Running CPU Address Error, data access - single-operand slice - test suite...
=== RESULT: ALL CHECKS PASSED ===
...
[100%] Built target verify
```

79 suites total, zero `[FAIL]` lines.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                                             | ...
 src/machine/am_cpu.c                                       | ...
 tests/machine/test_cpu_address_error_single_operand.c        | ...
```

Confirmed: no changes to `include/aminds/am_cpu.h`,
`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, or
any pre-R0315 test file.

## Result

**PASS.** The seventy-sixth Release executed under the CPU
Architecture Release Optimization Protocol - also the Release that
caught and fixed a latent conversion-script bug before it could
compound across future batches.
