# R0234 — Host-Side Validation Report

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

`test_cpu_addq` grew from 220 to 245 checks (+25). `test_cpu_subq`
grew from 217 to 242 checks (+25). One test-authoring bug caught and
fixed during Gate 4, before the first clean run: the initial
determinism test wrote both the opcode word and the operand data at
the same address (an accidental alias between the opcode fetch
address and the Predecrement-computed `An - 4` address), diagnosed via
the first `./build/test_cpu_addq` run and fixed by choosing a
non-overlapping data address. The proactive Gate-0 `grep` for affected
opcode shapes found zero collisions.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 include/aminds/am_cpu.h        | ...
 src/machine/am_cpu.c           | ...
 tests/machine/test_cpu_addq.c  | ...
 tests/machine/test_cpu_subq.c  | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `CMakeLists.txt`, `src/hal/rpi4/`, or any other
pre-R0234 test file.

## Result

**PASS.** All acceptance criteria satisfied. ADDQ.L/SUBQ.L
`#<data>,-(An)` are correctly decoded, including the re-derived
decrement-before-access ordering, full CCR computation, and correct
A7/usp/ssp aliasing. This opens ADDQ's/SUBQ's own third `<ea>`
mechanism, Predecrement, at `.L` size.
