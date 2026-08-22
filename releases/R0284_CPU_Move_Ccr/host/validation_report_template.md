# R0284 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake -S . -B build
$ cmake --build build --target test_cpu_move_ccr
[100%] Built target test_cpu_move_ccr
```

Clean build, zero warnings. Reconfigure was required before the new
`test_cpu_move_ccr` target existed.

## Test Execution

First `cmake --build build --target verify` attempt failed:
```
/bin/sh: 1: cannot open ea: No such file
```
Root cause: a literal `<ea>` inside a `COMMAND ... echo` string in
`CMakeLists.txt` was interpreted by the shell as input redirection.
Corrected to plain "ea" (no angle brackets) in that one string.
Re-run:

```
$ cmake -S . -B build
$ cmake --build build --target verify
...
Running CPU Move CCR - MOVE ea,CCR all twelve addressing modes - test suite...
=== Aminds CPU Move CCR verification (R0284: MOVE <ea>,CCR) ===
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_move_ccr`'s own 36 checks pass. Every other pre-existing
test in the repository continues to pass unchanged (52 suites total,
zero failures, confirmed via a zero-count grep for `[FAIL]` across
the entire `verify` run's own output).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                        | ...
 include/aminds/am_cpu.h               | ...
 src/machine/am_cpu.c                  | ...
 tests/machine/test_cpu_move_ccr.c     | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, `docs/adr/` (no new ADR), or any
pre-R0284 test file.

## Result

**PASS.** All acceptance criteria satisfied. `MOVE <ea>,CCR` is
correctly decoded across all twelve legal source addressing modes,
correctly REPLACES CCR's own low byte (not combining), and correctly
preserves the system byte. The forty-fifth Release executed under the
CPU Architecture Release Optimization Protocol.
