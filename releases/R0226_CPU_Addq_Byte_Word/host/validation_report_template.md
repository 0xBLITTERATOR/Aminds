# R0226 — Host-Side Validation Report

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
Running R0002-R0225 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_addq` grew from 44 to 95 checks (+51). All checks passed on
the first full build/test run. Zero test-authoring bugs this Release.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 include/aminds/am_cpu.h        | ...
 src/machine/am_cpu.c           | ...
 tests/machine/test_cpu_addq.c  | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `CMakeLists.txt`, `src/hal/rpi4/`, or any other
pre-R0226 test file.

## Result

**PASS.** All acceptance criteria satisfied. ADDQ.B/W #<data>,Dn is
correctly decoded, including partial-width preservation, full V/C/X
computation at each narrow width, the re-confirmed "V and C never both
set" structural fact, and both ADDQ-to-An exclusions (byte-reserved,
word-real). The ADDQ Dn-direct family is now complete at all three
sizes.
