# R0300 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake -S . -B build
$ cmake --build build --target test_cpu_exg
[100%] Built target test_cpu_exg
```

Clean build, zero warnings. Reconfigure was required before the new
`test_cpu_exg` target existed.

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU EXG Dx,Dy / Ax,Ay / Dx,Ay - test suite...
=== Aminds CPU EXG Dx,Dy / Ax,Ay / Dx,Ay verification (R0300) ===
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_exg`'s own 24 checks pass, clean on the first run. Every
other pre-existing test in the repository continues to pass unchanged
(69 suites total, zero `[FAIL]` lines across the entire `verify` run's
own output, confirmed via grep).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt              | ...
 include/aminds/am_cpu.h     | ...
 src/machine/am_cpu.c        | ...
 tests/machine/test_cpu_exg.c| ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, `docs/adr/` (no new ADR), or any
pre-R0300 test file.

## Result

**PASS.** All acceptance criteria satisfied. `EXG` is correctly
decoded and computed across all three register-pair forms, confirmed
to affect no CCR bits at all and to correctly read/write A7's own
current-mode alias in both directions. The sixty-first Release
executed under the CPU Architecture Release Optimization Protocol.
