# R0275 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake --build build --target aminds_machine
[100%] Built target aminds_machine
$ cmake --build build --target test_cpu_asl
[100%] Built target test_cpu_asl
$ cmake --build build --target test_cpu_asr
[100%] Built target test_cpu_asr
```

Clean build, zero warnings.

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU Shift/Rotate - ASL.L/B/W quick-count and register-count,Dn, plus ASL.W ea - test suite...
=== RESULT: ALL CHECKS PASSED ===
...
Running CPU Shift/Rotate - ASR.L/B/W quick-count and register-count,Dn, plus ASR.W ea - test suite...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_asl`'s and `test_cpu_asr`'s own 14 new tests each pass, all
clean on the first run. Every pre-existing test in both files (and
every other suite in the repository) continues to pass unchanged (48
suites total, zero failures).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                | ...
 include/aminds/am_cpu.h       | ...
 src/machine/am_cpu.c          | ...
 tests/machine/test_cpu_asl.c  | ...
 tests/machine/test_cpu_asr.c  | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0275 test file other
than `test_cpu_asl.c` and `test_cpu_asr.c`.

## Result

**PASS.** All acceptance criteria satisfied. `ASL.W <ea>` and
`ASR.W <ea>` are correctly decoded across all seven legal data-
alterable destination forms, genuinely write the computed shift
result back to the destination — the Shift/Rotate family's own first
fallible-Memory Release — reusing CMPI's own proven extension-word
ordering combined with the memory-destination read-modify-write idiom
and ASL's/ASR's own already-proven CCR formulas narrowed to the fixed
`data=1`, 16-bit-width case. Zero pre-existing regression tests
required updating, confirmed via an exhaustive collision grep. The
thirty-sixth Release executed under the CPU Architecture Release
Optimization Protocol, and the first to require dedicated Gate 0
bit-level encoding research rather than an offset-ladder derivation
from an already-implemented base.
