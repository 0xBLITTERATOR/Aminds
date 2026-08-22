# R0282 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake --build build --target test_cpu_ori test_cpu_andi test_cpu_eori
[100%] Built target test_cpu_ori
[100%] Built target test_cpu_andi
[100%] Built target test_cpu_eori
```

Clean build, zero warnings. No reconfigure needed — no new executables.

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU Or Immediate ... test suite...
...
test_ori_sr_basic
  [PASS] ...
(8 new ORI tests, all PASS)
...
Running CPU And Immediate ... test suite...
...
test_andi_sr_can_demote_itself_out_of_supervisor_mode
  [PASS] ...
(8 new ANDI tests, all PASS)
...
Running CPU Eor Immediate ... test suite...
...
(7 new EORI tests, all PASS)
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

All 22 new tests pass, clean on the first run. Every other
pre-existing test in the repository continues to pass unchanged (50
suites total, zero failures, confirmed via a zero-count grep for
`[FAIL]` across the entire `verify` run's own output).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 include/aminds/am_cpu.h            | ...
 src/machine/am_cpu.c               | ...
 tests/machine/test_cpu_andi.c      | ...
 tests/machine/test_cpu_eori.c      | ...
 tests/machine/test_cpu_ori.c       | ...
```

Confirmed: no changes to `CMakeLists.txt`, `am_machine.c`,
`am_machine.h`, `am_status.h`, `am_memory.h`/`.c`, `src/hal/rpi4/`,
`docs/adr/` (no new ADR), or any pre-R0282 test file other than the
three files above.

## Result

**PASS.** All acceptance criteria satisfied. `ANDI #imm,SR`,
`ORI #imm,SR`, and `EORI #imm,SR` are correctly decoded, each
enforcing Supervisor via R0281's own privilege-check helper, and each
correctly operating on the full 16-bit `sr` (confirmed distinct from
the CCR forms via dedicated differentiator tests, and confirmed
capable of genuine self-demotion out of Supervisor mode). The
forty-third Release executed under the CPU Architecture Release
Optimization Protocol.
