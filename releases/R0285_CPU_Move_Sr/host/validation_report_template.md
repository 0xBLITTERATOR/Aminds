# R0285 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake -S . -B build
$ cmake --build build --target test_cpu_move_sr
[100%] Built target test_cpu_move_sr
```

Clean build, zero warnings. Reconfigure was required before the new
`test_cpu_move_sr` target existed.

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU Move SR - MOVE ea,SR all twelve addressing modes - test suite...
=== Aminds CPU Move SR verification (R0285: MOVE <ea>,SR) ===
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_move_sr`'s own 40 checks pass, clean on the first run - no
repeat of R0284's own CMakeLists.txt shell-escaping bug, since plain
"ea" was used in the new echo string from the start. Every other
pre-existing test in the repository continues to pass unchanged (53
suites total, zero failures, confirmed via a zero-count grep for
`[FAIL]` across the entire `verify` run's own output).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                       | ...
 include/aminds/am_cpu.h              | ...
 src/machine/am_cpu.c                 | ...
 tests/machine/test_cpu_move_sr.c     | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, `docs/adr/` (no new ADR), or any
pre-R0285 test file.

## Result

**PASS.** All acceptance criteria satisfied. `MOVE <ea>,SR` is
correctly decoded across all twelve legal source addressing modes,
correctly enforces Supervisor via R0281's own helper, and correctly
replaces the FULL 16-bit `sr` (confirmed distinct from `MOVE <ea>,CCR`
via a dedicated differentiator test, and confirmed capable of genuine
self-demotion out of Supervisor mode, mirroring `ANDI #imm,SR`'s own
R0282 behavior). The forty-sixth Release executed under the CPU
Architecture Release Optimization Protocol.
