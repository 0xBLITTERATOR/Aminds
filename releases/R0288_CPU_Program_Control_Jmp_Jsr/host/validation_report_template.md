# R0288 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake -S . -B build
$ cmake --build build --target test_cpu_jmp_jsr
[100%] Built target test_cpu_jmp_jsr
```

Clean build, zero warnings. Reconfigure was required before the new
`test_cpu_jmp_jsr` target existed.

## Test Execution

First run: 21 checks failed across 7 test functions (six JSR
basic-correctness tests, plus the round-trip test's own RTS half),
traced to an out-of-range `ssp` value (`0x500`) and a subroutine
target address (`0x400`) exactly at Memory's own 1024-byte boundary
that the round-trip test's own second instruction fetch genuinely
dereferenced. Both corrected in the test file's own data. Re-run:

```
$ cmake --build build --target verify
...
Running CPU Program Control - JMP ea, JSR ea, all seven forms each - test suite...
=== Aminds CPU Program Control verification (R0288: JMP <ea>, JSR <ea>) ===
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_jmp_jsr`'s own 51 checks pass. Every other pre-existing
test in the repository continues to pass unchanged (55 suites total,
zero failures, confirmed via a zero-count grep for `[FAIL]` across
the entire `verify` run's own output).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                       | ...
 include/aminds/am_cpu.h              | ...
 src/machine/am_cpu.c                 | ...
 tests/machine/test_cpu_jmp_jsr.c     | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, `docs/adr/` (no new ADR), or any
pre-R0288 test file.

## Result

**PASS.** All acceptance criteria satisfied. `JMP <ea>` and
`JSR <ea>` are correctly decoded across all seven control-addressing
forms each, correctly implement pc-replacement (JMP) and push-then-
jump via the ordinary current-mode A7 alias (JSR), and are confirmed
exact inverses of RTS via a dedicated round-trip test. Two authoring-
time test-data bugs were caught and fixed on the first test run — no
production-code rework was required. The forty-ninth Release executed
under the CPU Architecture Release Optimization Protocol.
