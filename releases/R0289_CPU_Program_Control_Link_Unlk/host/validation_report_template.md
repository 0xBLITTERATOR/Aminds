# R0289 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake -S . -B build
$ cmake --build build --target test_cpu_link_unlk
[100%] Built target test_cpu_link_unlk
```

Clean build, zero warnings. Reconfigure was required before the new
`test_cpu_link_unlk` target existed.

## Implementation-time debugging (before the test file existed)

Two bugs were caught and fixed via direct hand-tracing and a
standalone debug harness during implementation, before
`test_cpu_link_unlk.c` was written:

1. LINK's own missing unconditional A7 commit (would have left the
   displacement-reservation step reading a stale pre-push A7 value
   for any non-A7 register).
2. UNLK's own overwrite-instead-of-build-on-top-of ordering (would
   have produced the wrong final stack pointer specifically for
   `UNLK A7`, dropping the final `+4` advance).

Both are documented in full in `specs/accuracy_classification.md`.

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU Program Control - LINK, UNLK - test suite...
=== Aminds CPU Program Control verification (R0289: LINK, UNLK) ===
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_link_unlk`'s own 26 checks pass, clean on the first run of
the finished test file (both bugs above were caught earlier, during
implementation itself). Every other pre-existing test in the
repository continues to pass unchanged (56 suites total, zero
failures, confirmed via a zero-count grep for `[FAIL]` across the
entire `verify` run's own output).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                        | ...
 include/aminds/am_cpu.h               | ...
 src/machine/am_cpu.c                  | ...
 tests/machine/test_cpu_link_unlk.c    | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, `docs/adr/` (no new ADR), or any
pre-R0289 test file.

## Result

**PASS.** All acceptance criteria satisfied. `LINK` and `UNLK` are
correctly decoded, correctly handle the `An == A7` self-referential
special case in both directions, and are confirmed exact inverses for
a non-A7 register via a dedicated round-trip test. The `LINK A7`/
`UNLK A7` non-round-trip property is documented as genuine hardware
behavior rather than asserted as a false round trip. The fiftieth
Release executed under the CPU Architecture Release Optimization
Protocol.
