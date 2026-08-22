# R0301 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake -S . -B build
$ cmake --build build --target test_cpu_reset_stop
[100%] Built target test_cpu_reset_stop
```

Clean build, zero warnings. Reconfigure was required before the new
`test_cpu_reset_stop` target existed.

## Self-Caught Test Bug

The first run of `test_reset_requires_supervisor_mode` failed two
checks: RESET's own opcode had been placed at address `0x20`, the
SAME address as vector 8's own table entry (`8*4=32=0x20`), so the
vector-table write silently overwrote the just-written opcode. Fixed
by moving the opcode to `0x120`. All checks passed after this one
correction.

## Canary-Opcode Correction Verification

```
$ cmake --build build --target test_cpu_instruction_cycle test_cpu_exception
[100%] Built target test_cpu_instruction_cycle
[100%] Built target test_cpu_exception
$ ./build/test_cpu_instruction_cycle | grep -A1 UNIMPLEMENTED
  [PASS] a legally-defined but undecoded opcode (DIVU.W Dy,Dx) returns AM_ERROR_OPCODE_NOT_IMPLEMENTED, not a crash
$ ./build/test_cpu_exception | grep -A1 misdecode_unimplemented
  [PASS] *** DIVU.W Dy,Dx (a legally-defined-but-undecoded opcode, NOT the reserved ILLEGAL encoding) still returns AM_ERROR_OPCODE_NOT_IMPLEMENTED
```

Both corrected files pass using the new `0x80C0` canary opcode.

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU RESET and STOP - test suite...
=== Aminds CPU RESET and STOP verification (R0301) ===
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_reset_stop`'s own 20 checks pass. Every other pre-existing
test in the repository continues to pass unchanged (70 suites total,
zero `[FAIL]` lines across the entire `verify` run's own output,
confirmed via grep).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                            | ...
 include/aminds/am_cpu.h                   | ...
 src/machine/am_cpu.c                      | ...
 tests/machine/test_cpu_exception.c        | ...
 tests/machine/test_cpu_instruction_cycle.c| ...
 tests/machine/test_cpu_reset_stop.c       | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, `docs/adr/` (no new ADR), or any
OTHER pre-R0301 test file beyond the two canary-opcode corrections.

## Result

**PASS.** All acceptance criteria satisfied. `RESET` and `STOP` are
correctly decoded, both correctly privileged, with RESET confirmed a
true no-op and STOP confirmed to correctly load the full `sr` from
its own immediate operand. The `0x4E70`-`0x4E77` reserved sub-range is
now 100% complete. The sixty-second Release executed under the CPU
Architecture Release Optimization Protocol.
