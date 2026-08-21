# R0253 — Host-Side Validation Report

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

Four extended suites — `test_cpu_btst` (18 new checks, 50 total),
`test_cpu_bchg`/`test_cpu_bclr`/`test_cpu_bset` (18 new checks each,
49 total each) — 72 new checks total, all passing on the first
build/test run. Zero test-authoring bugs.

One operational fix during Gate 4: the `verify` target's own initial
echo-string wording used literal parentheses (`Dn,(An)`), which the
shell interpreted as a syntax error - the same class of issue R0241's
own `<ea>` lesson already documented. Fixed by rewording to avoid
parentheses, re-verified by a clean `verify` run afterward.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                | ...
 include/aminds/am_cpu.h       | ...
 src/machine/am_cpu.c          | ...
 tests/machine/test_cpu_btst.c | ...
 tests/machine/test_cpu_bchg.c | ...
 tests/machine/test_cpu_bclr.c | ...
 tests/machine/test_cpu_bset.c | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0253 test file other
than the four Bit Manipulation files themselves.

## Result

**PASS.** All acceptance criteria satisfied. `BTST`/`BCHG`/`BCLR`/
`BSET Dn,(An)` are correctly decoded, confirming the modulo-8 bit-
number formula (genuinely different from the Dn form's own modulo-32),
BTST's own first-ever fallible operation, and BCHG's/BCLR's/BSET's own
genuine Memory read-modify-write reusing ADDQ's own R0230 idiom. This
is the fourteenth Release executed under the CPU Architecture Release
Optimization Protocol, and the first to move the milestone's own
active focus away from the now-complete Shift/Rotate family.
