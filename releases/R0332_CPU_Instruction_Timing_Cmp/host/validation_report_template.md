# R0332 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-23
**Gate:** 4 — Dual-Layer Validation (Host-Side only; Target N/A)

Every figure below was produced by the orchestrating session re-running
the configure, build and suites itself, in a clean out-of-tree build
directory (`build_gate4_r0332`, removed after use).

## Build

```
$ rm -rf build_gate4_r0332
$ cmake -S . -B build_gate4_r0332 -DCMAKE_BUILD_TYPE=Debug   # rc 0
$ cmake --build build_gate4_r0332 --target verify             # rc 0
```

Clean configure and build from scratch: **0 `warning:` lines, 0
`error:` lines**.

## First-run results — no correction needed

`test_cpu_timing_cmp.c` (114 checks) and the sampled
`test_match_rows_b6` extension to `test_cpu_timing_access_count.c` (56
checks, 28 of the 57 forms — every addressing mode at least once for
both CMP and CMPA, plus every register-direct self case exhaustively
at every applicable size) both passed on their first run. The
interpretive question at this batch's own core — whether Table 8-4's
CMP/CMPA row genuinely carries no `**` bump marker on its Long line,
unlike ADD/SUB/AND/OR — was resolved by re-reading the transcribed
source text and by direct code inspection before any generator was
written, and the cross-check confirms the resolution against real bus
behaviour for every addressing mode and every register-direct self
case measured.

## Full Regression

- **20,578 `[PASS]`, 0 `[FAIL]`.**
- **97 suite "ALL CHECKS PASSED" banners.**
- `rc 0`.

20,408 (R0331's own baseline) + 170 new checks (114 + 56) = 20,578.

## Zero-Diff Confirmation

```
$ git diff --stat -- include/aminds/am_cpu.h include/aminds/am_memory.h \
    src/machine/am_memory.c include/aminds/am_chipset.h \
    src/machine/am_chipset.c include/aminds/am_timing.h \
    src/machine/am_timing.c include/aminds/am_machine.h \
    src/machine/am_machine.c include/aminds/am_status.h \
    src/hal/ src/bootstrap/ releases/R0327_CPU_Instruction_Timing_Move/ \
    releases/R0328_CPU_Instruction_Timing_Add/ \
    releases/R0329_CPU_Instruction_Timing_Sub/ \
    releases/R0330_CPU_Instruction_Timing_And_Or/ \
    releases/R0331_CPU_Instruction_Timing_Eor/ docs/adr/ \
    tests/machine/test_cpu_timing_move.c \
    tests/machine/test_cpu_timing_add.c \
    tests/machine/test_cpu_timing_sub.c \
    tests/machine/test_cpu_timing_and_or.c \
    tests/machine/test_cpu_timing_eor.c \
    tests/machine/test_cpu_timing_exposure.c
(empty)
```

Confirmed empty, including `include/aminds/am_cpu.h`.

## No dynamic allocation

```
$ grep -rE '\b(malloc|calloc|realloc|free)\s*\(' src/machine/ src/hal/
(no matches)
```

## Out-of-scope observation, unchanged

`.claude/settings.json` and `CLAUDE.md` remain modified on disk from
the same out-of-scope process noted at R0328-R0331's own Gate 4. Still
not reverted, still not bundled into this Release's commits.

## Result

**PASS.** All 57 CMP.B/W/L and CMPA.W/L dispatch rows now publish real,
doubly-verified `EXACT` timing data — CMP and CMPA reach 100%
timing-data coverage of their own existing dispatch-table surface
(CMP's pre-existing "no An source" addressing-mode gap is unaffected).
Bare-Metal Target Validation is Not Applicable (see
`target/NOT_APPLICABLE.md`).
