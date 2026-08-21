# R0255 — Host-Side Validation Report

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

Four extended suites — `test_cpu_btst` (17 new checks, 96 total),
`test_cpu_bchg`/`test_cpu_bclr`/`test_cpu_bset` (16 new checks each,
94 total each) — 65 new checks total, all passing on the first
build/test run. Zero test-authoring bugs.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                | ...
 include/aminds/am_cpu.h       | ...
 src/machine/am_cpu.c          | ...
 tests/machine/test_cpu_btst.c | ...
 tests/machine/test_cpu_bchg.c | ...
 tests/machine/test_cpu_bclr.c | ...
 tests/machine/test_cpu_bset.c | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0255 test file other
than the four Bit Manipulation files themselves.

## Result

**PASS.** All acceptance criteria satisfied. `BTST`/`BCHG`/`BCLR`/
`BSET #<data>,(An)` are correctly decoded, confirming the bit-number
extension word is read before the destination is accessed, and that
the two are genuinely independent fallible steps. Deliberately scoped
to ONLY the Address Register Indirect submode, since it cannot itself
prove the extension-word ORDERING relative to an addressing-mode
extension word - that proof is left to a future Release covering
Displacement/Indexed/Absolute submodes. The sixteenth Release executed
under the CPU Architecture Release Optimization Protocol.
