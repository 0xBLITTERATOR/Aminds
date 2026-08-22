# R0310 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Pre-Test-File Sanity Check

```
$ ./debug_addr_error
status=0(expect 0=AM_OK) pc=0x00000200(expect 0x200) sr=0x2015(expect supervisor set, trace clear)
ssp=0x000002F2(expect 0x2F2 = 0x300-14)
status_word=0x001A(expect bit4=1[read] bit3=1[instr] fc=2[user program] => 0x001A)
fault_addr=0x00000101(expect 0x101)
ir=0x0000(expect 0x0000 placeholder)
sr_pushed=0x0015(expect 0x0015, the OLD sr)
pc_pushed=0x00000101(expect 0x101, the faulting pc)
```

Every field of the Group-0 frame confirmed correct on the first
attempt.

## Immediate Full-Regression Check (Before Writing New Tests)

```
$ cmake --build build --target verify
...
test_subx_b_preserves_upper_bits
  [FAIL] 0x14 - 3 - 1(X) == 0x10 (byte width)
test_subx_w_preserves_upper_bits
  [FAIL] 0x14 - 3 - 1(X) == 0x10 (word width)
=== RESULT: 2 CHECK(S) FAILED ===
```

Both traced to arbitrary odd-`pc` opcode placement, harmless before
this Release, no longer harmless now that real alignment enforcement
exists. A proactive scan of the entire test suite confirmed exactly
one other odd-`pc` occurrence (`test_cpu_exception.c`), which calls
`am_cpu_raise_exception` directly and required no change.

## Build (after corrections)

```
$ cmake --build build --target test_cpu_address_error
[100%] Built target test_cpu_address_error
```

Clean build, zero warnings.

## Standalone Test Execution

```
$ ./build/test_cpu_address_error
=== Aminds CPU Address Error verification (R0310, instruction-fetch only) ===
...
=== RESULT: ALL CHECKS PASSED ===
```

All 26 checks pass on the first run.

## Full Regression (after corrections)

```
$ cmake --build build --target verify
...
Running CPU Address Error, instruction fetch only - test suite...
=== Aminds CPU Address Error verification (R0310, instruction-fetch only) ===
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

Every other pre-existing test in the repository continues to pass
unchanged (74 suites total, zero `[FAIL]` lines across the entire
`verify` run's own output, confirmed via grep).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                                      | ...
 docs/adr/0010-address-error-group-0-exception-frame.md | ...
 include/aminds/am_cpu.h                             | ...
 src/machine/am_cpu.c                                | ...
 tests/machine/test_cpu_address_error.c              | ...
 tests/machine/test_cpu_addx_subx.c                  | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any OTHER pre-R0310 test file
beyond the one intentional correction.

## Result

**PASS.** All acceptance criteria satisfied. Address Error correctly
traps on an odd-`pc` instruction fetch with the full, real Group-0
frame pushed. The seventy-first Release executed under the CPU
Architecture Release Optimization Protocol, and the first to
introduce a new ADR since R0279.
