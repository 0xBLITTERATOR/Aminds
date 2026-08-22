# R0307 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Pre-Test-File Sanity Checks

```
$ ./debug_movem_write
AI: status=0 word@100=0x1111(expect 0x1111) word@102=0x2222(expect 0x2222) a0=0x00000100(expect 0x100 unchanged) pc=0x00000014(expect 0x14)
PD: status=0 word@1FE(D0,bit15)=0x0000(expect 0xAAAA) word@1FC(A7,bit0)=0xAAAA(expect 0x0300) ...
```

The AI-form result confirmed the ascending-order mechanism correct on
the first attempt. The PD-form result did NOT match the (incorrectly
derived) expectation in the debug script itself — traced to the
script's own setup error (A7 defaults to the `usp` alias in User
mode, not `ssp`, since `am_cpu_init` zeroes `sr`). Corrected:

```
$ ./debug_movem_write2
status=0 word@1FE(A7,bit0,processed_first)=0xBBBB(expect 0xBBBB) word@1FC(D0,bit15,processed_second)=0xAAAA(expect 0xAAAA) a0=0x000001FC(expect 0x1FC) pc=0x00000014(expect 0x14)
```

Confirms the reversed-bit-order derivation exactly: bit 0 (processed
first) maps to register index 15 (A7); bit 15 (processed second) maps
to register index 0 (D0).

## Build

```
$ cmake --build build --target test_cpu_movem_write
[100%] Built target test_cpu_movem_write
```

Clean build, zero warnings.

## Standalone Test Execution

```
$ ./build/test_cpu_movem_write
=== Aminds CPU MOVEM.W register-list,<ea> verification (R0307, write direction) ===
...
=== RESULT: ALL CHECKS PASSED ===
```

All 39 checks pass on the first run.

## Full Regression

```
$ cmake --build build --target verify
...
Running CPU MOVEM.W register-list,ea - register-to-memory, word size - test suite...
=== Aminds CPU MOVEM.W register-list,<ea> verification (R0307, write direction) ===
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

Every other pre-existing test in the repository continues to pass
unchanged (71 suites total, zero `[FAIL]` lines across the entire
`verify` run's own output, confirmed via grep).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                       | ...
 include/aminds/am_cpu.h              | ...
 src/machine/am_cpu.c                 | ...
 tests/machine/test_cpu_movem_write.c | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, `docs/adr/` (no new ADR), or any
pre-R0307 test file.

## Result

**PASS.** All acceptance criteria satisfied. `MOVEM.W register-
list,<ea>` is correctly decoded and wired for the register-to-memory
direction, word size, across all six in-scope addressing forms, with
predecrement's own reversed bit order, decrement-before-write
ordering, and the addressing-register-in-its-own-list edge case all
independently verified. With this Release, MOVEM.W's own entire
addressing surface at word size is complete. The sixty-eighth Release
executed under the CPU Architecture Release Optimization Protocol.
