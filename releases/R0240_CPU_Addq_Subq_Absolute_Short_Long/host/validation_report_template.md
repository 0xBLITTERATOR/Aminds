# R0240 — Host-Side Validation Report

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

`test_cpu_addq` grew from 368 to 390 checks (+22). `test_cpu_subq`
grew from 365 to 387 checks (+22). Zero test-authoring bugs - all
checks passed on the first build/test run for both files, despite
this Release's own twelve-handler batched scope (the first Release
executed under the CPU Architecture Release Optimization Protocol).
The proactive Gate-0 `grep` for all twelve affected opcode shapes
found zero collisions.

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
pre-R0240 test file.

## Result

**PASS.** All acceptance criteria satisfied. ADDQ/SUBQ
`#<data>,(xxx).W`/`#<data>,(xxx).L` are correctly decoded at all three
sizes, including the `0xF1FF` mask shape (no register field at all),
Absolute Short's own sign-extension, Absolute Long's own direct
32-bit read and `pc += 6`. **This CLOSES ADDQ's/SUBQ's own ENTIRE
`<ea>` addressing-mode phase — all seven mechanisms, at all three
sizes, for both mnemonics.**
