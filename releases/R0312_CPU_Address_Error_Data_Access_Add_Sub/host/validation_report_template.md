# R0312 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
```

Clean build, zero warnings, after the scripted conversion touched 64
handlers across `am_cpu.c`.

## Immediate Full-Regression Check (Before Writing New Tests)

```
$ cmake --build build --target verify
...
[100%] Built target verify
```

Zero `[FAIL]` lines. No pre-existing test relied on an odd data
address for any of the 92 converted call sites.

## Standalone Test Execution

```
$ ./build/test_cpu_address_error_add_sub
=== Aminds CPU Address Error data-access verification (R0312, ADD/SUB slice) ===
...
=== RESULT: ALL CHECKS PASSED ===
```

All 21 checks pass on the first run.

## Full Regression (final)

```
$ cmake --build build --target verify
...
Running CPU Address Error, data access - ADD/SUB slice - test suite...
=== Aminds CPU Address Error data-access verification (R0312, ADD/SUB slice) ===
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

Every other pre-existing test in the repository continues to pass
unchanged (76 suites total, zero `[FAIL]` lines across the entire
`verify` run's own output, confirmed via grep).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                                          | ...
 src/machine/am_cpu.c                                    | ...
 tests/machine/test_cpu_address_error_add_sub.c           | ...
```

Confirmed: no changes to `include/aminds/am_cpu.h`,
`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or any pre-R0312 test file.

## Result

**PASS.** All acceptance criteria satisfied. Address Error correctly
traps on an odd data-access address for all 64 converted ADD/SUB
handlers, with zero regressions. The seventy-third Release executed
under the CPU Architecture Release Optimization Protocol, and the
first to formally record a Gate Model Policy decision (Sonnet
throughout) per the Concurrent Release Protocol's own new addendum.
