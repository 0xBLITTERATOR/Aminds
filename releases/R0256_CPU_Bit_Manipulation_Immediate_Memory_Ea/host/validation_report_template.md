# R0256 — Host-Side Validation Report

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

Four extended suites — `test_cpu_btst` (30 new checks, 126 total),
`test_cpu_bchg`/`test_cpu_bclr`/`test_cpu_bset` (30 new checks each,
124 total each) — 120 new checks total, all passing on the first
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
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0256 test file other
than the four Bit Manipulation files themselves.

## Result

**PASS.** All acceptance criteria satisfied. `BTST`/`BCHG`/`BCLR`/
`BSET #<data>,<ea>` are correctly decoded for all six remaining
data-alterable Memory submodes, genuinely proving the two-extension-
word ordering R0255's own AI submode could not independently
establish. **With this freeze, Bit Manipulation's own immediate-bit-
number source is complete across every data-alterable destination
mode**, matching the register-bit-number source's own R0254
completion - the seventeenth Release executed under the CPU
Architecture Release Optimization Protocol.
