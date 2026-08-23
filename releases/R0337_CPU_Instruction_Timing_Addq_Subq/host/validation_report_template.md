# R0337 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-23
**Gate:** 4 — Dual-Layer Validation (Host-Side only; Target N/A)

Every figure below was produced by the orchestrating session re-running
the configure, build and suites itself, in a clean out-of-tree build
directory (`build_gate4_r0337`, removed after use).

## Build

```
$ rm -rf build_gate4_r0337
$ cmake -S . -B build_gate4_r0337 -DCMAKE_BUILD_TYPE=Debug   # rc 0
$ cmake --build build_gate4_r0337 --target verify             # rc 0
```

Clean configure and build from scratch: **0 `warning:` lines, 0
`error:` lines**.

## First-run results — no correction needed

`test_cpu_timing_addq_subq.c` (104 checks) and the sampled
`test_match_rows_b7e` extension to `test_cpu_timing_access_count.c`
(48 checks, 24 of the 52 forms) both passed on their first run. This
batch's own key questions — the footnote's own correct reading (Byte
An form absent, not Long), the 3-bit quick-data opcode encoding, and
the ADDQ-vs-SUBQ Word `op #,An` asymmetry — were all resolved by
direct code inspection before any generator was written, and the
cross-check confirms the resolution against real bus behaviour for
every `op #,An` form.

## Full Regression

- **21,122 `[PASS]`, 0 `[FAIL]`.**
- **102 suite "ALL CHECKS PASSED" banners.**
- `rc 0`.

20,970 (R0336's own baseline) + 152 new checks (104 + 48) = 21,122.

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
    releases/R0336_CPU_Instruction_Timing_Moveq/ docs/adr/ \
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
the same out-of-scope process noted at R0328-R0336's own Gate 4. Still
not reverted, still not bundled into this Release's commits.

## Result

**PASS.** All 52 ADDQ.B/W/L and SUBQ.B/W/L dispatch rows now publish
real, doubly-verified `EXACT` timing data — ADDQ and SUBQ reach 100%
timing-data coverage of their own existing dispatch-table surface.
**Table 8-5 is now closed entirely**, except the six ANDI/EORI/ORI-to-
CCR/SR forms explicitly deferred to a future Table 8-12 batch.
Bare-Metal Target Validation is Not Applicable (see
`target/NOT_APPLICABLE.md`).
