# R0324 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake -S . -B build
$ cmake --build build --target test_cpu_interrupt
[ 75%] Built target aminds_machine
[100%] Built target test_cpu_interrupt
```

Clean build, zero warnings, under the same `-Wall -Wextra -Werror`
configuration established in R0001.

## Standalone Test Execution

```
$ ./build/test_cpu_interrupt
=== ... ===
...
=== RESULT: ALL CHECKS PASSED ===
$ echo $?
0
```

All 73 checks pass on the first run. Independently re-run and
confirmed by the orchestrating session (Gate 4), not just reported by
the Gate 3 implementation agent.

## Full Regression

```
$ cmake --build build --target verify
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
$ echo $?
0
```

88 suites total, 19169 individual checks, zero `[FAIL]` lines,
independently re-run and confirmed. Both already-frozen IPL-
preservation tests (`test_cpu_exception.c`, `test_cpu_trap.c`) pass
unmodified.

## Zero-Diff Confirmation

```
$ git diff --stat -- src/machine/am_machine.c include/aminds/am_machine.h \
    include/aminds/am_status.h include/aminds/am_memory.h \
    src/machine/am_memory.c src/hal/
(empty)
```

Confirmed empty, independently re-run. `am_cpu_raise_exception`'s own
call-site count is now 8 (7 pre-existing + this Release's own single
internal call), confirmed by `grep`, matching ADR-0012's own
prediction exactly.

## Result

**PASS.** The eighty-fifth Release executed under the CPU
Architecture Release Optimization Protocol, and the first requiring
Gate 2 escalation to Opus in this session. `am_cpu_request_autovector_
interrupt` is fully implemented and host-tested; nothing is wired into
any execution loop, by design (ADR-0012). Bare-Metal Target Validation
is Not Applicable — see `target/NOT_APPLICABLE.md`.
