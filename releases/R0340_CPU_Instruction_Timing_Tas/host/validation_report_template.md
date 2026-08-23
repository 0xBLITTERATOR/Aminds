# R0340 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-23
**Gate:** 4 — Dual-Layer Validation (Host-Side only; Target N/A)

Every figure below was produced by the orchestrating session re-running
the configure, build and suites itself, in a clean out-of-tree build
directory (`build_gate4_r0340`, removed after use).

## Build

```
$ rm -rf build_gate4_r0340
$ cmake -S . -B build_gate4_r0340 -DCMAKE_BUILD_TYPE=Debug   # rc 0
$ cmake --build build_gate4_r0340 --target verify             # rc 0
```

Clean configure and build from scratch: **0 `warning:` lines, 0
`error:` lines**.

## First-run results — the hypothesis confirmed exactly, no correction needed

`test_cpu_timing_tas.c` (16 checks) passed on its first run, publishing
the documented, composed values for all 8 forms exactly as printed in
Table 8-6.

`test_match_rows_b8c` (2 checks, TAS's own Register form) passed on
its first run, confirming no lock-cycle gap applies where no memory
access occurs at all.

`test_tas_indivisible_lock_exception_list` (7 checks, all 7 memory
forms exhaustively) **passed on its first run** — the decisive
confirmation of this Release's own central finding. Every one of the 7
forms showed a real bus access exactly one read short of the
documented, published value, writes identical, exactly as predicted
from (a) direct inspection of all 7 handler bodies before any test was
written, and (b) the Amiga Hardware Reference Manual's own
independent, already-vetted remark about TAS's own indivisible bus
lock (R0325's Research record, finding F-6). No transcription error,
no composition-formula error, no test-authoring bug — a genuine,
uniform, real hardware-behaviour gap, confirmed on the first attempt.

## Full Regression

- **21,435 `[PASS]`, 0 `[FAIL]`.**
- **105 suite "ALL CHECKS PASSED" banners.**
- `rc 0`.

21,410 (R0339's own baseline) + 25 new checks (16 + 9) = 21,435.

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
    releases/R0339_CPU_Instruction_Timing_Nbcd/ docs/adr/ \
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
    tests/machine/test_cpu_timing_exposure.c
(empty)

$ git diff --stat -- releases/R0326_CPU_Instruction_Timing_Exposure/specs/instruction_timing_semantics.md
(empty)
```

Confirmed empty, including `include/aminds/am_cpu.h` AND R0326's own
frozen spec file — this Release's own new S-2/X-P7 registration lives
entirely in this batch's own documents and in
`MACHINE_TIMING_MILESTONE_STATE.md`, per Manifest Sec 11.2.

## No dynamic allocation

```
$ grep -rE '\b(malloc|calloc|realloc|free)\s*\(' src/machine/ src/hal/
(no matches)
```

## Out-of-scope observation, unchanged

`.claude/settings.json` and `CLAUDE.md` remain modified on disk from
the same out-of-scope process noted at R0328-R0339's own Gate 4. Still
not reverted, still not bundled into this Release's commits.

## Result

**PASS.** All 8 TAS dispatch rows now publish real, doubly-verified
`EXACT` timing data — TAS reaches 100% timing-data coverage of its own
existing dispatch-table surface, with a fully disclosed, tested, and
primary-source-corroborated divergence from this model's own real bus
behaviour (S-2/X-P7). Bare-Metal Target Validation is Not Applicable
(see `target/NOT_APPLICABLE.md`).
