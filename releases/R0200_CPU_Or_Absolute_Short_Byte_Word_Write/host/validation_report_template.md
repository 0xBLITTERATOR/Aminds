# Host-Side Validation Report — R0200

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-19

## Build

```
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
```

Clean build, zero warnings.

## Test Execution

First run: 3 checks FAILED (see `specs/validation_strategy.md` for the
root cause and fix — poisoned `0xFFFF` register values copy-adapted
from AND's own `&`-semantics tests, plus one miscopied assertion
literal). After the fix:

```
$ cmake --build build --target verify
...
=== RESULT: ALL CHECKS PASSED ===
Running R0002-R0200 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_or` grew from 1452 to 1523 checks (+71, from 40 new test
functions). All checks passed after the three test-authoring fixes.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 include/aminds/am_cpu.h     | ...
 src/machine/am_cpu.c        | ...
 tests/machine/test_cpu_or.c | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `CMakeLists.txt`, `src/hal/rpi4/`,
`tests/machine/test_cpu_and.c`, or any other pre-R0200 test file.

## Result

**PASS.** All acceptance criteria satisfied. OR's own Absolute Short
mechanism reaches 100% completion at every size and direction — the
sixth of OR's own ten addressing-mode mechanisms to reach that full
state.
