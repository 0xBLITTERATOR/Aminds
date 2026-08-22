# R0322 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
```

Clean build, zero warnings.

## First Verify Attempt (Shell-Quoting Bug Found)

```
$ cmake --build build --target verify
...
/bin/sh: 1: Syntax error: "(" unexpected
gmake: *** [Makefile:1265: verify] Error 2
```

Literal parentheses in the new echo string (`"...MOVEM slice
(FINAL)..."`, the same R0284-class bug) broke the shell. Fixed
immediately by removing the parentheses.

## Verify After the Fix

```
$ cmake --build build --target verify
...
[100%] Built target verify
```

Zero `[FAIL]` lines.

## Standalone Test Execution

```
$ ./build/test_cpu_address_error_movem
=== Aminds CPU Address Error data-access verification (R0322, MOVEM slice - FINAL) ===
...
=== RESULT: ALL CHECKS PASSED ===
```

All 12 checks pass on the first run.

## Full Regression (final)

```
$ cmake --build build --target verify
...
Running CPU Address Error, data access - MOVEM slice, final - test suite...
=== RESULT: ALL CHECKS PASSED ===
...
[100%] Built target verify
```

86 suites total, zero `[FAIL]` lines, including R0306's/R0307's/
R0308's own original MOVEM suites confirmed still passing.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                                   | ...
 src/machine/am_cpu.c                             | ...
 tests/machine/test_cpu_address_error_movem.c       | ...
```

Confirmed: no changes to `include/aminds/am_cpu.h`,
`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, or
any pre-R0322 test file.

## Result

**PASS.** The eighty-third Release executed under the CPU Architecture
Release Optimization Protocol. The data-access Address Error rollout
campaign's own disclosed 871-call-site scope is now 100% complete.
