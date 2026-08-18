# Host-Side Validation Report — R0135

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-18

## Build

```
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
```

Clean build, zero warnings.

## Test Execution

One test-authoring bug was caught and fixed during this Gate (see
`tests/README.md` and `specs/validation_strategy.md`) — the byte-size
effective-address-failure test used an in-bounds poison address,
reused uncritically from R0134's own `.L`-sized template. Fixed by
switching to a genuinely out-of-bounds byte address. After the fix:

```
$ cmake --build build --target verify
...
=== RESULT: ALL CHECKS PASSED ===
Running R0002-R0135 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_cmp` grew from 709 to 762 checks (+53, from 29 new test
functions). All checks passed after the fix.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 include/aminds/am_cpu.h      | ...
 src/machine/am_cpu.c         | ...
 tests/machine/test_cpu_cmp.c | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `CMakeLists.txt`, `src/hal/rpi4/`, or any other
pre-R0135 test file.

## Result

**PASS.** All acceptance criteria satisfied. CMP's own Absolute Short
mechanism is now 100% complete (the SIXTH of ten).
