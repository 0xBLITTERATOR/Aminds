# R0323 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Post-Conversion Call-Count Scan (Before Building)

```
handle_bsr: 2 conversions (expected 1) - investigated, fixed
```

## Build (after the handle_bsr fix)

```
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
```

Clean build, zero warnings.

## Immediate Full-Regression Check (Two Failures Found)

```
$ cmake --build build --target verify
...
test_rte_sr_pop_failure_leaves_cpu_completely_unchanged
  [FAIL] the sr pop fails when it runs past Memory's own range
  [FAIL] cpu state is completely unchanged
=== RESULT: 2 CHECK(S) FAILED ===
```

Both traced to an odd `ssp`/`usp` value used as an arbitrary out-of-
range address; a proactive whole-suite scan of every PEA/JSR/BSR/RTS/
RTR/RTE/LINK test file confirmed exactly two occurrences and no
others. Both corrected.

## Verify After Corrections

```
$ cmake --build build --target verify
...
[100%] Built target verify
```

Zero `[FAIL]` lines.

## Standalone Test Execution (One Test-Authoring Fix)

```
$ ./build/test_cpu_address_error_sp_relative
...
  [FAIL] the fault address in the pushed frame is the odd usp
=== RESULT: 1 CHECK(S) FAILED ===
```

The expected fault address was wrong (PEA faults on the COMPUTED
push address, usp-4, not usp itself). Corrected the assertion, not
the implementation.

## Standalone Test Execution (Final)

```
$ ./build/test_cpu_address_error_sp_relative
=== Aminds CPU Address Error data-access verification (R0323, SP-relative slice) ===
...
=== RESULT: ALL CHECKS PASSED ===
```

All 20 checks pass.

## Full Regression (final)

```
$ cmake --build build --target verify
...
Running CPU Address Error, data access - SP-relative slice - test suite...
=== RESULT: ALL CHECKS PASSED ===
...
[100%] Built target verify
```

87 suites total, zero `[FAIL]` lines.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                                          | ...
 src/machine/am_cpu.c                                    | ...
 tests/machine/test_cpu_address_error_sp_relative.c        | ...
 tests/machine/test_cpu_exception.c                       | ...
 tests/machine/test_cpu_rtr.c                             | ...
```

Confirmed: no changes to `include/aminds/am_cpu.h`,
`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, or
any other pre-R0323 test file beyond the two intentional corrections.

## Result

**PASS.** The eighty-fourth Release executed under the CPU
Architecture Release Optimization Protocol. Address Error's own
data-access coverage, including the SP-relative implicit push/pop
family, is now 100% complete.
