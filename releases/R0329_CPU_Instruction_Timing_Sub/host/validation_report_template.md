# R0329 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-23
**Gate:** 4 — Dual-Layer Validation (Host-Side only; Target N/A)

Every figure below was produced by the orchestrating session re-running
the configure, build and suites itself, in a clean out-of-tree build
directory (`build_gate4_r0329`, removed after use).

## Build

```
$ rm -rf build_gate4_r0329
$ cmake -S . -B build_gate4_r0329 -DCMAKE_BUILD_TYPE=Debug   # rc 0
$ cmake --build build_gate4_r0329 --target verify             # rc 0
```

Clean configure and build from scratch: **0 `warning:` lines, 0
`error:` lines**.

## First-run results — no correction needed

`test_cpu_timing_sub.c` (156 checks) and the `test_match_rows_b3`
extension to `test_cpu_timing_access_count.c` (52 checks) both passed
on their first run. The opcode-encoding convention that caused 12
first-run failures at R0328 (register operand at bits 11-9 regardless
of direction) was verified against SUB's own handler code before this
Release's generator was written, and held unchanged.

## Full Regression

- **20,016 `[PASS]`, 0 `[FAIL]`.**
- **94 suite "ALL CHECKS PASSED" banners.**
- `rc 0`.

19,808 (R0328's own baseline) + 208 new checks (156 + 52) = 20,016.

## Zero-Diff Confirmation

```
$ git diff --stat -- include/aminds/am_cpu.h include/aminds/am_memory.h \
    src/machine/am_memory.c include/aminds/am_chipset.h \
    src/machine/am_chipset.c include/aminds/am_timing.h \
    src/machine/am_timing.c include/aminds/am_machine.h \
    src/machine/am_machine.c include/aminds/am_status.h \
    src/hal/ src/bootstrap/ releases/R0327_CPU_Instruction_Timing_Move/ \
    releases/R0328_CPU_Instruction_Timing_Add/ docs/adr/ \
    tests/machine/test_cpu_timing_move.c \
    tests/machine/test_cpu_timing_add.c \
    tests/machine/test_cpu_timing_exposure.c
(empty)
```

Confirmed empty, including `include/aminds/am_cpu.h`.

## No dynamic allocation

```
$ grep -rE '\b(malloc|calloc|realloc|free)\s*\(' src/machine/ src/hal/
(no matches)
```

## Out-of-scope observation, unchanged from R0328

`.claude/settings.json` and `CLAUDE.md` remain modified on disk from
the same out-of-scope process noted at R0328's own Gate 4. Still not
reverted, still not bundled into this Release's commits.

## Result

**PASS.** All 78 SUB.B/W/L and SUBA.W/L dispatch rows now publish real,
triple-verified `EXACT` timing data — SUB/SUBA's own addressing-mode
surface reaches 100% timing-data coverage. Bare-Metal Target Validation
is Not Applicable (see `target/NOT_APPLICABLE.md`).
