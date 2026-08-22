# R0291 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake -S . -B build
$ cmake --build build --target test_cpu_negx
[100%] Built target test_cpu_negx
```

Clean build, zero warnings. Reconfigure was required before the new
`test_cpu_negx` target existed.

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU Arithmetic - NEGX.B/.W/.L, Dn and all seven data-alterable memory forms - test suite...
=== Aminds CPU Arithmetic - NEGX.B/.W/.L, Dn and all seven data-alterable memory forms verification (R0291) ===
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_negx`'s own 65 checks pass, clean on the first run. Every
other pre-existing test in the repository continues to pass unchanged
(60 suites total, zero `[FAIL]` lines across the entire `verify` run's
own output, confirmed via grep).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                    | ...
 include/aminds/am_cpu.h           | ...
 src/machine/am_cpu.c              | ...
 tests/machine/test_cpu_negx.c     | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, `docs/adr/` (no new ADR), or any
pre-R0291 test file.

## Result

**PASS.** All acceptance criteria satisfied. `NEGX.B/.W/.L` are
correctly decoded and computed across Dn and all seven data-alterable
memory forms, consuming the incoming X flag as a genuine input, with
a genuine sticky-Z flag confirmed at every relevant boundary,
including a real-purpose demonstration via a two-instruction chain.
The entire `0100 0dd0` single-operand family (CLR/NEG/NOT/NEGX) is now
100% complete. The fifty-second Release executed under the CPU
Architecture Release Optimization Protocol.
