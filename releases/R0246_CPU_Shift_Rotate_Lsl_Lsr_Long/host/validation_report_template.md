# R0246 — Host-Side Validation Report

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

Two new suites — `test_cpu_lsl` (19 checks) and `test_cpu_lsr` (20
checks) — 39 checks total, all passing on the first build/test run.
Zero test-authoring bugs: R0245's own MATCH-constant lesson was
applied proactively this time.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                | ...
 include/aminds/am_cpu.h       | ...
 src/machine/am_cpu.c          | ...
 tests/machine/test_cpu_lsl.c  | ... (new file)
 tests/machine/test_cpu_lsr.c  | ... (new file)
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0246 test file.

## Result

**PASS.** All acceptance criteria satisfied. `LSL.L`/`LSR.L
#<data>,Dn` are correctly decoded, confirming V is always clear for
both (unlike ASL, proven with the exact operand that sets V there) and
LSR's own zero-fill result (contrasted against ASR's own sign-
extension). This is the seventh Release executed under the CPU
Architecture Release Optimization Protocol.
