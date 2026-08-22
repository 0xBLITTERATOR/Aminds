# R0286 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake --build build --target test_cpu_move_sr
[100%] Built target test_cpu_move_sr
```

Clean build, zero warnings. No reconfigure needed — no new
executables (extended an already-registered source file).

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU Move SR - MOVE ea,SR all twelve addressing modes - test suite...
=== Aminds CPU Move SR verification (R0285: MOVE <ea>,SR) ===
...
test_move_sr_dest_ai_basic
  [PASS] ...
(13 new destination-form tests, all PASS)
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_move_sr`'s own 13 new tests pass, clean on the first run.
Every other pre-existing test in the repository continues to pass
unchanged (53 suites total — unchanged count from R0285 since no new
executable was added — zero failures, confirmed via a zero-count grep
for `[FAIL]` across the entire `verify` run's own output).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 include/aminds/am_cpu.h              | ...
 src/machine/am_cpu.c                 | ...
 tests/machine/test_cpu_move_sr.c     | ...
```

Confirmed: no changes to `CMakeLists.txt`, `am_machine.c`,
`am_machine.h`, `am_status.h`, `am_memory.h`/`.c`, `src/hal/rpi4/`,
`docs/adr/` (no new ADR), or any pre-R0286 test file other than
`test_cpu_move_sr.c` itself.

## Result

**PASS.** All acceptance criteria satisfied. `MOVE SR,<ea>` is
correctly decoded across all eight legal destination forms, correctly
unprivileged, correctly writes the full 16-bit `sr` with no CCR
effect, and correctly implemented as a clean write with no discarded
read — resolving the one open question this family's own Gate 0 line
had flagged. **With this Release, the entire five-form `MOVE to/from
SR/CCR/USP` family is 100% complete.** The forty-seventh Release
executed under the CPU Architecture Release Optimization Protocol.
