# R0236 — Host-Side Validation Report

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

`test_cpu_addq` grew from 263 to 285 checks (+22). `test_cpu_subq`
grew from 260 to 282 checks (+22). Zero test-authoring bugs - all
checks passed on the first build/test run for both files, with
R0234's own address-collision lesson applied proactively (pre-planned
separated opcode/data ranges, extended to Displacement's own distinct
effective-address shape) rather than rediscovered. The proactive
Gate-0 `grep` for affected opcode shapes found zero collisions.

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
pre-R0236 test file.

## Result

**PASS.** All acceptance criteria satisfied. ADDQ.L/SUBQ.L
`#<data>,(d16,An)` are correctly decoded, including the sign-extended
displacement, the extension-word read as a genuinely new third
fallible operation, the `pc += 4` advance, and the complete absence of
any auto-modify — the first ADDQ/SUBQ `<ea>` mechanism with an
extension word. **Displacement is now OPEN for ADDQ and SUBQ at `.L`
size (R0236)** — the fourth of their own seven expected `<ea>`
mechanisms, with the `.B`/`.W` second wave deferred to R0237.
