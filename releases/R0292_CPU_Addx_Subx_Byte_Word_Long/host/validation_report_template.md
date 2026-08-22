# R0292 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-22

## Build

```
$ cmake -S . -B build
$ cmake --build build --target test_cpu_addx_subx
[100%] Built target test_cpu_addx_subx
```

Clean build, zero warnings. Reconfigure was required before the new
`test_cpu_addx_subx` target existed.

## Build-System Issue Caught and Fixed

The first `verify` attempt failed with a shell syntax error
("`(` unexpected") caused by a literal `-(Ay),-(Ax)` inside a
`CMakeLists.txt` `COMMAND ... echo` string - the shell interpreted the
parentheses. Fixed by rewording the echo string to "predecrement
forms" instead, the same class of issue R0284's own `<ea>` lesson
already flagged (any future `COMMAND`-string wording should avoid
shell metacharacters entirely).

## Test Execution

```
$ cmake --build build --target verify
...
Running CPU Arithmetic - ADDX.B/.W/.L and SUBX.B/.W/.L, Dy,Dx and predecrement forms - test suite...
=== Aminds CPU Arithmetic - ADDX.B/.W/.L and SUBX.B/.W/.L, Dy,Dx and -(Ay),-(Ax) verification (R0292) ===
...
=== RESULT: ALL CHECKS PASSED ===
...
Running R0002-R0227 static architecture check...
=== Checking src/machine and src/hal for dynamic allocation ===
  [PASS] no malloc/calloc/realloc/free in src/machine/ or src/hal/
[100%] Built target verify
```

`test_cpu_addx_subx`'s own 62 checks pass, clean on the first run
(after the CMakeLists.txt fix above). Every other pre-existing test in
the repository continues to pass unchanged (62 suites total, zero
`[FAIL]` lines across the entire `verify` run's own output, confirmed
via grep).

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                        | ...
 include/aminds/am_cpu.h               | ...
 src/machine/am_cpu.c                  | ...
 tests/machine/test_cpu_addx_subx.c    | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, `docs/adr/` (no new ADR), or any
pre-R0292 test file.

## Result

**PASS.** All acceptance criteria satisfied. `ADDX.B/.W/.L` and
`SUBX.B/.W/.L` are correctly decoded and computed across `Dy,Dx` and
`-(Ay),-(Ax)`, consuming the incoming X flag as a genuine input, with
a genuine sticky-Z flag, and full-atomicity register-commit discipline
confirmed for both predecrement forms. The load-bearing R/M
bit-position derivation is confirmed collision-free against ADD's own
real `Dn,-(An)` opcode. The fifty-third Release executed under the CPU
Architecture Release Optimization Protocol.
