# R0233 — Host-Side Validation Report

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

`test_cpu_addq` grew from 202 to 220 checks (+18). `test_cpu_subq`
grew from 199 to 217 checks (+18). Zero test-authoring bugs - all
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
pre-R0233 test file.

## Result

**PASS.** All acceptance criteria satisfied. ADDQ.B/W/SUBQ.B/W
`#<data>,(An)+` are correctly decoded, including the A7 byte-width
postincrement-by-2 exception, observable for the first time in
ADDQ's/SUBQ's own history. **Postincrement is now CLOSED entirely for
both ADDQ and SUBQ, at all three sizes (R0232-R0233)** — the second of
their own seven expected `<ea>` mechanisms to reach full closure.
