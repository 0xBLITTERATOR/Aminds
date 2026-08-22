# R0309 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Pre-Test-File Sanity Check

```
$ ./debug_movep
ER.W: status=0 d1=0xFFFF1234(expect 0xFFFF1234) pc=0x00000014(expect 0x14)
RE.L: status=0 bytes=0x12,0x34,0x56,0x78(expect 0x12,0x34,0x56,0x78) pc=0x00000014(expect 0x14)
```

Both the read-direction (partial-register preserve) and write-
direction (four-byte interleaved write) mechanisms confirmed correct
on the first attempt.

## Build

```
$ cmake --build build --target test_cpu_movep
[100%] Built target test_cpu_movep
```

Clean build, zero warnings.

## First Test Run: One Self-Caught Setup Bug

```
$ ./build/test_cpu_movep | grep -c '\[FAIL\]'
1
```

`test_movep_w_re_mid_transfer_failure_leaves_earlier_byte_committed`
failed - traced to the test's own displacement extension word still
being non-zero (copy-pasted from an earlier test), shifting the
effective address away from the intended boundary. Fixed by zeroing
the displacement for that specific test.

## Standalone Test Execution (after the fix)

```
$ ./build/test_cpu_movep
=== Aminds CPU MOVEP.W/.L verification (R0309) ===
...
=== RESULT: ALL CHECKS PASSED ===
```

All 33 checks pass.

## Full Regression

```
$ cmake --build build --target verify
...
Running CPU MOVEP.W/.L both directions - test suite...
=== Aminds CPU MOVEP.W/.L verification (R0309) ===
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

Every other pre-existing test in the repository continues to pass
unchanged (73 suites total, zero `[FAIL]` lines across the entire
`verify` run's own output, confirmed via grep).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                 | ...
 include/aminds/am_cpu.h        | ...
 include/aminds/am_memory.h     | ...
 src/machine/am_cpu.c           | ...
 tests/machine/test_cpu_movep.c | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`src/machine/am_memory.c`, `src/hal/rpi4/`, `docs/adr/` (no new ADR),
or any pre-R0309 test file.

## Result

**PASS.** All acceptance criteria satisfied. `MOVEP.W`/`MOVEP.L`,
both directions, are correctly decoded and wired, with the byte-
interleaved transfer mechanism and the disclosed non-atomic failure
policy independently verified. With this Release, every named
mnemonic this codebase's own milestone tracking has carried is now
at least minimally addressed. The seventieth Release executed under
the CPU Architecture Release Optimization Protocol.
