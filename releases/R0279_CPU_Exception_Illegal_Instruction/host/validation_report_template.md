# R0279 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake -S . -B build
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
$ cmake --build build --target test_cpu_exception
[100%] Built target test_cpu_exception
```

Clean build, zero warnings. Reconfigure (`cmake -S . -B build`) was
required before the new `test_cpu_exception` target existed, unlike
every R0269-R0278 Release which extended an already-configured
executable.

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU Exception Entry - am_cpu_raise_exception, ILLEGAL, RTE - test suite...
=== Aminds CPU Exception Entry verification (R0279: am_cpu_raise_exception, ILLEGAL, RTE) ===
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_exception`'s own 18 new tests pass, clean on the second run
(one test-data addressing bug — an out-of-bounds fetch address used
in several RTE tests — was caught and fixed after the first run; see
`specs/validation_strategy.md` for the full root-cause account). Every
pre-existing test in the repository continues to pass unchanged (48
prior suites plus this Release's own, 49 total, zero failures).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                          | ...
 docs/adr/0009-cpu-exception-entry-primitive.md | ...
 include/aminds/am_cpu.h                 | ...
 src/machine/am_cpu.c                    | ...
 tests/machine/test_cpu_exception.c      | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0279 test file.

## Result

**PASS.** All acceptance criteria satisfied. `am_cpu_raise_exception`
correctly implements the real 6-byte exception stack frame (PC then
SR, real hardware push order) targeting `ssp` explicitly. `ILLEGAL`
(`0x4AFC`) and `RTE` (`0x4E73`) are correctly decoded and are exact
inverses of each other, confirmed via a direct round-trip test.
`AM_ERROR_OPCODE_NOT_IMPLEMENTED`'s own "legal but undecoded" contract
is completely unchanged, confirmed via a dedicated TRAP #0 regression
test. The fortieth Release executed under the CPU Architecture
Release Optimization Protocol, and the first Release since R0123
(ADR-0008) to introduce a new ADR.
