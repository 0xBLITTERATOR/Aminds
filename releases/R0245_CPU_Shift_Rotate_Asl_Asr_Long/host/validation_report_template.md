# R0245 — Host-Side Validation Report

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

Two new suites — `test_cpu_asl` (21 checks) and `test_cpu_asr` (18
checks) — 39 checks total. ONE genuine bug was caught by the first
run of `test_cpu_asl` (every check failed, starting with the most
basic "returns AM_OK" check) - the MATCH-constant field-baking
mistake documented in `specs/asl_asr_semantics.md`. Diagnosed via a
standalone scratch C reproduction and fixed before this Release's own
clean run. All 39 checks passed after the fix.

## Scope Diff Confirmation

```
$ git diff --stat HEAD~1
 CMakeLists.txt                | ...
 include/aminds/am_cpu.h       | ...
 src/machine/am_cpu.c          | ...
 tests/machine/test_cpu_asl.c  | ... (new file)
 tests/machine/test_cpu_asr.c  | ... (new file)
```

Confirmed: no changes to `am_machine.c`, `am_machine.h`, `am_status.h`,
`am_memory.h`/`.c`, `src/hal/rpi4/`, or any pre-R0245 test file.

## Result

**PASS.** All acceptance criteria satisfied. `ASL.L`/`ASR.L
#<data>,Dn` are correctly decoded, confirming a genuinely new CCR
shape (V and C can both be set together for ASL, unlike ADDQ; V is
always clear for ASR) re-derived directly from Musashi's own reference
handlers. This is the sixth Release executed under the CPU
Architecture Release Optimization Protocol, and opens the Shift/Rotate
family - the largest remaining unscoped mnemonic family in this
milestone.
