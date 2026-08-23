# R0331 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-23
**Gate:** 4 — Dual-Layer Validation (Host-Side only; Target N/A)

Every figure below was produced by the orchestrating session re-running
the configure, build and suites itself, in a clean out-of-tree build
directory (`build_gate4_r0331`, removed after use).

## Build

```
$ rm -rf build_gate4_r0331
$ cmake -S . -B build_gate4_r0331 -DCMAKE_BUILD_TYPE=Debug   # rc 0
$ cmake --build build_gate4_r0331 --target verify             # rc 0
```

Clean configure and build from scratch: **0 `warning:` lines, 0
`error:` lines**.

## First-run results — no correction needed

`test_cpu_timing_eor.c` (48 checks) and the exhaustive
`test_match_rows_b5` extension to `test_cpu_timing_access_count.c` (48
checks, all 24 forms) both passed on their first run. The interpretive
question at this batch's own core — whether Table 8-4's `***`-marked
EOR cell is a composition base or a complete standalone value — was
resolved by direct code inspection before any generator was written,
and the exhaustive cross-check confirms the resolution against real
bus behaviour for every form, including `EOR Dn,Dn` at all three
sizes.

## Full Regression

- **20,408 `[PASS]`, 0 `[FAIL]`.**
- **96 suite "ALL CHECKS PASSED" banners.**
- `rc 0`.

20,312 (R0330's own baseline) + 96 new checks (48 + 48) = 20,408.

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
    releases/R0330_CPU_Instruction_Timing_And_Or/ docs/adr/ \
    tests/machine/test_cpu_timing_move.c \
    tests/machine/test_cpu_timing_add.c \
    tests/machine/test_cpu_timing_sub.c \
    tests/machine/test_cpu_timing_and_or.c \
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
the same out-of-scope process noted at R0328-R0330's own Gate 4. Still
not reverted, still not bundled into this Release's commits.

## Result

**PASS.** All 24 EOR.B/W/L dispatch rows now publish real,
triple-verified `EXACT` timing data — EOR's own addressing-mode
surface reaches 100% timing-data coverage, the third mnemonic family
(after MOVE/MOVEA and SUB/SUBA) to do so. Bare-Metal Target Validation
is Not Applicable (see `target/NOT_APPLICABLE.md`).
