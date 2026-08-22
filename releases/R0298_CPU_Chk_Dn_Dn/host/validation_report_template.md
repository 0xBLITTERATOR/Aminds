# R0298 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake -S . -B build
$ cmake --build build --target test_cpu_chk
[100%] Built target test_cpu_chk
```

Clean build, zero warnings. Reconfigure was required before the new
`test_cpu_chk` target existed.

## Self-Caught Test-Design Correction

The first run of the newly-written test file surfaced 2 failures in
`test_chk_raise_exception_failure_leaves_cpu_completely_unchanged`:
the test had assumed leaving vector 6's own table entry
"uninitialized" (but still in-range, memory zero-filled by
`am_memory_init`) would cause the vector read itself to fail. This
codebase's own Memory model only fails reads on genuinely out-of-range
addresses, so the read succeeded (returning a zero handler address)
instead. Corrected to use the same "ssp too small for the push"
technique `test_cpu_trap.c`'s own via-dispatch failure test already
established. All checks passed after this one correction.

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU CHK.W Dy,Dx - test suite...
=== Aminds CPU CHK.W Dy,Dx verification (R0298) ===
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_chk`'s own 26 checks pass. Every other pre-existing test in
the repository continues to pass unchanged (68 suites total, zero
`[FAIL]` lines across the entire `verify` run's own output, confirmed
via grep).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt              | ...
 include/aminds/am_cpu.h     | ...
 src/machine/am_cpu.c        | ...
 tests/machine/test_cpu_chk.c| ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, `docs/adr/` (no new ADR), or any
pre-R0298 test file.

## Result

**PASS.** All acceptance criteria satisfied. `CHK.W Dy,Dx` is
correctly decoded, correctly traps to vector 6 with the right `N`
value for both boundary violations, correctly leaves N/Z/V/C
completely untouched in the in-bounds case, and never affects `X` in
any case. The fifty-ninth Release executed under the CPU Architecture
Release Optimization Protocol.
