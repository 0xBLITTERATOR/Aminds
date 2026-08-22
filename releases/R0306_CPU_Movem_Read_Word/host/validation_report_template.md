# R0306 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Pre-Test-File Sanity Check

```
$ gcc -std=c17 -Wall -Wextra -I include debug_movem.c build/libaminds_machine.a -o debug_movem
$ ./debug_movem
status=0 (AM_OK=0)
d[0]=0x00001111 (expect 0x00001111)
d[2]=0xFFFFFFFF (expect 0xFFFFFFFF, sign-extended)
a[1]=0x00002222 (expect 0x00002222)
a[0]=0x00000100 (expect unchanged 0x00000100, AI has no side effect)
pc=0x00000014 (expect 0x00000014)
```

The core mechanism (register-list decode, bit order, sign-extension,
`pc` advancement) confirmed correct before the full test file was
written.

## Build

```
$ cmake --build build --target test_cpu_movem
[100%] Built target test_cpu_movem
```

Clean build, zero warnings.

## Standalone Test Execution

```
$ ./build/test_cpu_movem
=== Aminds CPU MOVEM.W <ea>,register-list verification (R0306) ===
...
=== RESULT: ALL CHECKS PASSED ===
```

All 40 checks pass on the first run.

## Full Regression: One Shell-Quoting Bug Caught and Fixed

```
$ cmake --build build --target verify
...
/bin/sh: 1: Syntax error: "(" unexpected
```

An unescaped literal parenthesis in this Release's own new `COMMAND
... echo` string broke the shell. Fixed by removing the parentheses,
matching every other echo string in `CMakeLists.txt`'s own
established plain-text convention.

```
$ cmake --build build --target verify
...
Running CPU MOVEM.W ea,register-list - memory-to-register, word size - test suite...
=== Aminds CPU MOVEM.W <ea>,register-list verification (R0306) ===
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

Every other pre-existing test in the repository continues to pass
unchanged (70 suites total, zero `[FAIL]` lines across the entire
`verify` run's own output, confirmed via grep).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                 | ...
 include/aminds/am_cpu.h        | ...
 src/machine/am_cpu.c           | ...
 tests/machine/test_cpu_movem.c | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, `docs/adr/` (no new ADR), or any
pre-R0306 test file.

## Result

**PASS.** All acceptance criteria satisfied. `MOVEM.W <ea>,register-
list` is correctly decoded and wired for the memory-to-register
direction, word size, across all eight in-scope addressing forms,
with the register-list bit order, sign-extension, and the disclosed
non-atomic failure policy all independently verified. The sixty-
seventh Release executed under the CPU Architecture Release
Optimization Protocol.
