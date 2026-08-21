# R0229 — Host-Side Validation Report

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

`test_cpu_addq` grew from 94 to 120 checks (+26). `test_cpu_subq` grew
from 94 to 116 checks (+22). One test-authoring bug caught and fixed
during Gate 4, before the first clean run: every new test initially
used out-of-bounds memory addresses (`0x400`-`0x4C0`, exceeding the
1024-byte `AM_MEMORY_INTERIM_SIZE`), diagnosed via a standalone
scratch reproduction and fixed by moving addresses into the valid
`0x000`-`0x0D0` range. No cross-file surprises this Release - the
proactive Gate-0 `grep` for affected opcode shapes caught and fixed
all four affected regressions before implementation, unlike R0228's
own reactive corrections.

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
pre-R0229 test file.

## Result

**PASS.** All acceptance criteria satisfied. ADDQ.W/L and SUBQ.W/L
`#<data>,An` are correctly decoded, including the full-32-bit-update
behavior, the completely-untouched CCR, and correct A7/usp/ssp
aliasing in both privilege modes. This is this project's first-ever
address-register-destination arithmetic implementation. Both ADDQ's
and SUBQ's own Dn-direct AND An-direct forms are now complete; the
only remaining unstarted ADDQ/SUBQ surface is the `<ea>`
memory-destination form.
