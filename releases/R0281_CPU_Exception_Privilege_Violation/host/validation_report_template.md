# R0281 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake --build build --target test_cpu_exception test_cpu_trap
[100%] Built target test_cpu_exception
[100%] Built target test_cpu_trap
```

Clean build, zero warnings. No reconfigure needed — no new executables.

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU Exception Entry - am_cpu_raise_exception, ILLEGAL, RTE - test suite...
=== Aminds CPU Exception Entry verification (R0279: am_cpu_raise_exception, ILLEGAL, RTE) ===
...
test_rte_raises_privilege_violation_when_supervisor_clear
  [PASS] ...
test_rte_privilege_violation_does_not_pop_the_original_frame
  [PASS] ...
test_rte_privilege_violation_vector_read_failure_propagates
  [PASS] ...
test_rte_privilege_violation_is_deterministic_across_instances
  [PASS] ...
=== RESULT: ALL CHECKS PASSED ===
...
Running CPU Exception TRAP - TRAP #0-#15 - test suite...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_exception`'s own 4 new tests pass, clean on the first run.
All 6 corrected pre-existing tests (5 in `test_cpu_exception.c`, 1 in
`test_cpu_trap.c`) continue to pass. Every other pre-existing test in
the repository continues to pass unchanged (50 suites total, zero
failures, confirmed via a zero-count grep for `[FAIL]` across the
entire `verify` run's own output).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 include/aminds/am_cpu.h              | ...
 src/machine/am_cpu.c                 | ...
 tests/machine/test_cpu_exception.c   | ...
 tests/machine/test_cpu_trap.c        | ...
```

Confirmed: no changes to `CMakeLists.txt`, `am_machine.c`,
`am_machine.h`, `am_status.h`, `am_memory.h`/`.c`, `src/hal/rpi4/`,
`docs/adr/` (no new ADR), or any pre-R0281 test file other than the
two files above. `k_opcode_table[]`'s own row count and entry-count
comment are unchanged — confirmed no new dispatch-table rows.

## Result

**PASS.** All acceptance criteria satisfied. `RTE` executed with
Supervisor clear now correctly raises Privilege Violation (vector 8)
instead of performing its own pop/restore effect, confirmed via full
frame verification and a dedicated test proving the original stack
frame is never touched. The forty-second Release executed under the
CPU Architecture Release Optimization Protocol, and the third Release
extending R0279's own exception-entry primitive — the only one of the
three so far to add zero new opcode-table rows.
