# R0257 — Host-Side Validation Report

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

`test_cpu_btst` — 25 new checks, 151 total, all passing on the first
build/test run. Zero test-authoring bugs, including the immediate
form's own genuinely re-derived (not assumed) base-address offset.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                | ...
 include/aminds/am_cpu.h       | ...
 src/machine/am_cpu.c          | ...
 tests/machine/test_cpu_btst.c | ...
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, `test_cpu_bchg.c`, `test_cpu_bclr.c`,
`test_cpu_bset.c`, or any other pre-R0257 test file.

## Result

**PASS.** All acceptance criteria satisfied. `BTST Dn,(d16,PC)` /
`Dn,(d8,PC,Xn)` / `#<data>,(d16,PC)` / `#<data>,(d8,PC,Xn)` are
correctly decoded, with the immediate form's own PC-relative base
address correctly tracking its own SECOND extension word rather than
the register form's own first-extension-word convention. **With this
freeze, Bit Manipulation is complete in its entirety** — both
bit-number sources, every data-alterable destination mode, and BTST's
own PC-relative control addressing — the eighteenth Release executed
under the CPU Architecture Release Optimization Protocol.
