# R0232 — Host-Side Validation Report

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

`test_cpu_addq` grew from 178 to 202 checks (+24). `test_cpu_subq`
grew from 175 to 199 checks (+24). Zero test-authoring bugs - all
checks passed on the first build/test run for both files. The
proactive Gate-0 `grep` for affected opcode shapes found zero
collisions.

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
pre-R0232 test file.

## Result

**PASS.** All acceptance criteria satisfied. ADDQ.L/SUBQ.L
`#<data>,(An)+` are correctly decoded, including the write-back-only-
on-success ordering, full CCR computation, and correct A7/usp/ssp
aliasing (with the increment applied correctly). This opens ADDQ's/
SUBQ's own second `<ea>` mechanism, Postincrement, at `.L` size.
