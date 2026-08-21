# R0247 — Host-Side Validation Report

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

Two new suites — `test_cpu_rol` (18 checks) and `test_cpu_ror` (18
checks) — 36 checks total, all passing on the first build/test run.
Zero test-authoring bugs: R0245's own MATCH-constant lesson was
applied correctly for the third consecutive Shift/Rotate Release.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                | ...
 include/aminds/am_cpu.h       | ...
 src/machine/am_cpu.c          | ...
 tests/machine/test_cpu_rol.c  | ... (new file)
 tests/machine/test_cpu_ror.c  | ... (new file)
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0247 test file.

## Result

**PASS.** All acceptance criteria satisfied. `ROL.L`/`ROR.L
#<data>,Dn` are correctly decoded, confirming X is NOT touched at all
by Rotate (a genuine difference from every Shift instruction) via a
two-sided test pair per mnemonic, and that the wrapped bit is
correctly preserved rather than lost. This is the eighth Release
executed under the CPU Architecture Release Optimization Protocol.
