# R0280 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake -S . -B build
$ cmake --build build --target test_cpu_trap test_cpu_exception test_cpu_instruction_cycle
[100%] Built target test_cpu_trap
[100%] Built target test_cpu_exception
[100%] Built target test_cpu_instruction_cycle
```

Clean build, zero warnings. Reconfigure was required before the new
`test_cpu_trap` target existed.

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU Exception TRAP - TRAP #0-#15 - test suite...
=== Aminds CPU Exception TRAP verification (R0280: TRAP #0-#15) ===
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_trap`'s own 21 new tests pass, clean on the first run.
`test_cpu_instruction_cycle` and `test_cpu_exception` both continue
to pass after their own canary-opcode correction (TRAP #0 → NBCD Dn).
Every other pre-existing test in the repository continues to pass
unchanged (49 prior suites plus this Release's own, 50 total, zero
failures).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                            | ...
 include/aminds/am_cpu.h                   | ...
 src/machine/am_cpu.c                      | ...
 tests/machine/test_cpu_exception.c        | ...
 tests/machine/test_cpu_instruction_cycle.c| ...
 tests/machine/test_cpu_trap.c             | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, `docs/adr/` (no new ADR), or any
pre-R0280 test file other than the two canary-opcode corrections.

## Result

**PASS.** All acceptance criteria satisfied. `TRAP #0` through
`TRAP #15` are correctly decoded, each mapping to its own correct
vector (32-47), pushing the address of the instruction after TRAP
(not TRAP's own address) — confirmed distinct from ILLEGAL's own
fault semantics via a dedicated round-trip test. The temporary pc+2
advance `handle_trap` applies is correctly rolled back on any
underlying failure. The forty-first Release executed under the CPU
Architecture Release Optimization Protocol, and the second Release
extending R0279's own exception-entry primitive.
