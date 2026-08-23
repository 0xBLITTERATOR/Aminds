# R0336 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-23
**Gate:** 4 — Dual-Layer Validation (Host-Side only; Target N/A)

Every figure below was produced by the orchestrating session re-running
the configure, build and suites itself, in a clean out-of-tree build
directory (`build_gate4_r0336`, removed after use).

## Build

```
$ rm -rf build_gate4_r0336
$ cmake -S . -B build_gate4_r0336 -DCMAKE_BUILD_TYPE=Debug   # rc 0
$ cmake --build build_gate4_r0336 --target verify             # rc 0
```

Clean configure and build from scratch: **0 `warning:` lines, 0
`error:` lines**.

## First-run results — no correction needed

`test_cpu_timing_moveq.c` (6 checks) and the `test_match_rows_b7d`
extension to `test_cpu_timing_access_count.c` (2 checks) both passed
on their first run. MOVEQ's own zero-memory-access shape and lack of
extension word were confirmed against `handle_moveq`'s own body before
any generator was written.

## Full Regression

- **20,970 `[PASS]`, 0 `[FAIL]`.**
- **101 suite "ALL CHECKS PASSED" banners.**
- `rc 0`.

20,962 (R0335's own baseline) + 8 new checks (6 + 2) = 20,970.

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
    releases/R0331_CPU_Instruction_Timing_Eor/ \
    releases/R0332_CPU_Instruction_Timing_Cmp/ \
    releases/R0333_CPU_Instruction_Timing_Addi_Subi/ \
    releases/R0334_CPU_Instruction_Timing_Andi_Eori_Ori/ \
    releases/R0335_CPU_Instruction_Timing_Cmpi/ docs/adr/ \
    tests/machine/test_cpu_timing_move.c \
    tests/machine/test_cpu_timing_add.c \
    tests/machine/test_cpu_timing_sub.c \
    tests/machine/test_cpu_timing_and_or.c \
    tests/machine/test_cpu_timing_eor.c \
    tests/machine/test_cpu_timing_cmp.c \
    tests/machine/test_cpu_timing_addi_subi.c \
    tests/machine/test_cpu_timing_andi_eori_ori.c \
    tests/machine/test_cpu_timing_cmpi.c \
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
the same out-of-scope process noted at R0328-R0335's own Gate 4. Still
not reverted, still not bundled into this Release's commits.

## Result

**PASS.** MOVEQ's own single dispatch row now publishes real, verified
`EXACT` timing data — 100% coverage of a one-row mnemonic. Bare-Metal
Target Validation is Not Applicable (see `target/NOT_APPLICABLE.md`).
