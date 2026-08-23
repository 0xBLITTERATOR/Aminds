# R0341 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-23
**Gate:** 4 — Dual-Layer Validation (Host-Side only; Target N/A)

Every figure below was produced by the orchestrating session re-running
the configure, build and suites itself, in a clean out-of-tree build
directory (`build_gate4_r0341`, removed after use).

## Build

```
$ rm -rf build_gate4_r0341
$ cmake -S . -B build_gate4_r0341 -DCMAKE_BUILD_TYPE=Debug   # rc 0
$ cmake --build build_gate4_r0341 --target verify             # rc 0
```

Clean configure and build from scratch: **0 `warning:` lines, 0
`error:` lines**.

## First-run results — no correction needed

`test_cpu_timing_scc.c` (60 checks, all 30 reachable forms) and the
exhaustive `test_match_rows_b8d` extension to
`test_cpu_timing_access_count.c` (60 checks, all 30 reachable forms)
both passed on their first run. Gate 0's own analysis — zero memory
access regardless of outcome, confirmed directly against
`resolve_scc`'s own body before any generator was written — predicted
a clean match at every one of the 30 forms, and the instrumented
cross-check confirmed it exactly, with no divergence anywhere.

## Full Regression

- **21,555 `[PASS]`, 0 `[FAIL]`.**
- **106 suite "ALL CHECKS PASSED" banners.**
- `rc 0`.

21,435 (R0340's own baseline) + 120 new checks (60 + 60) = 21,555.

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
    releases/R0335_CPU_Instruction_Timing_Cmpi/ \
    releases/R0336_CPU_Instruction_Timing_Moveq/ \
    releases/R0337_CPU_Instruction_Timing_Addq_Subq/ \
    releases/R0338_CPU_Instruction_Timing_Clr_Neg_Negx_Not/ \
    releases/R0339_CPU_Instruction_Timing_Nbcd/ \
    releases/R0340_CPU_Instruction_Timing_Tas/ docs/adr/ \
    tests/machine/test_cpu_timing_move.c \
    tests/machine/test_cpu_timing_add.c \
    tests/machine/test_cpu_timing_sub.c \
    tests/machine/test_cpu_timing_and_or.c \
    tests/machine/test_cpu_timing_eor.c \
    tests/machine/test_cpu_timing_cmp.c \
    tests/machine/test_cpu_timing_addi_subi.c \
    tests/machine/test_cpu_timing_andi_eori_ori.c \
    tests/machine/test_cpu_timing_cmpi.c \
    tests/machine/test_cpu_timing_moveq.c \
    tests/machine/test_cpu_timing_addq_subq.c \
    tests/machine/test_cpu_timing_clr_neg_negx_not.c \
    tests/machine/test_cpu_timing_nbcd.c \
    tests/machine/test_cpu_timing_tas.c \
    tests/machine/test_cpu_timing_exposure.c
(empty)
```

Confirmed empty, including `include/aminds/am_cpu.h`.
`test_cpu_timing_exposure.c`'s own diff is also empty — Scc was never
used as a placeholder opcode.

## No dynamic allocation

```
$ grep -rE '\b(malloc|calloc|realloc|free)\s*\(' src/machine/ src/hal/
(no matches)
```

## Out-of-scope observation, unchanged

`.claude/settings.json` and `CLAUDE.md` remain modified on disk from
the same out-of-scope process noted at R0328-R0340's own Gate 4. Still
not reverted, still not bundled into this Release's commits.

## Result

**PASS.** All 16 Scc dispatch rows now publish real, outcome-dependent
`EXACT` timing data — Scc's own Register-direct form reaches 100%
timing-data coverage of its own existing dispatch-table surface. The
Memory column remains entirely unaddressed, disclosed explicitly as a
pre-existing CPU-implementation gap (Section 5 of this Release's own
semantics spec), not a timing-data omission. Bare-Metal Target
Validation is Not Applicable (see `target/NOT_APPLICABLE.md`).
