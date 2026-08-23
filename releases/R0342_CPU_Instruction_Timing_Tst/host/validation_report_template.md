# R0342 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-23
**Gate:** 4 — Dual-Layer Validation (Host-Side only; Target N/A)

Every figure below was produced by the orchestrating session re-running
the configure, build and suites itself, in a clean out-of-tree build
directory (`build_gate4_r0342`, removed after use).

## Build

```
$ rm -rf build_gate4_r0342
$ cmake -S . -B build_gate4_r0342 -DCMAKE_BUILD_TYPE=Debug   # rc 0
$ cmake --build build_gate4_r0342 --target verify             # see below
```

Clean configure and build from scratch: **0 `warning:` lines, 0
`error:` lines** at every step.

## Pre-swap run — the predicted failure, observed, not assumed

TST's own 24 rows were implemented and tested BEFORE the mandatory
placeholder swap (Section 7 of the Release Document). `verify` was run
in this state and genuinely failed (`rc 2`):

```
[FAIL] *** a not-yet-attached form reads UNAVAILABLE 0(0/0): the dispatcher's backstop
       overwrites the previous execution's EXACT 4(1/0), so a stale value can never
       masquerade as fresh data
[FAIL] *** an un-attached form whose execution ended in a centrally-published exception
       entry still reads UNAVAILABLE: the row gate masks the central publication until that
       form's own batch lands - one uniform rule, asserted deliberately, so the campaign
       cannot leak a half-attached form
=== RESULT: 2 CHECK(S) FAILED ===
```

`verify`'s own recipe stops at the first non-zero COMMAND, so
`test_cpu_timing_access_count`'s own third affected test never ran in
that same pass; it was run directly (`./build_gate4_r0342/test_cpu_timing_access_count`)
and also failed on its own:

```
[FAIL] and it publishes UNAVAILABLE 0(0/0) - so the measurement above cannot be mistaken for
       a validated documented value
=== RESULT: 1 CHECK(S) FAILED ===
```

`test_publication_is_deterministic` did not fail in either run (its
own assertion compares two identical CPUs to each other, not to any
specific `kind`) — matching R0338's own precedent exactly: a stale
comment/opcode, not a hard failure. All three hard failures confirm
**necessity** of the placeholder swap by direct observation, not
assumption.

## Post-swap run — the fix, confirmed

All four call sites were swapped to `AM_CPU_OPCODE_ASL_W_AI_MATCH`
(confirmed still gated `0`). `verify` was re-run in the same clean
tree:

```
$ cmake --build build_gate4_r0342 --target verify   # rc 0
```

- **0 `[FAIL]` lines.**
- **21,651 `[PASS]` lines.**
- **107 suite "ALL CHECKS PASSED" banners.**

21,555 (R0341's own baseline) + 96 new checks (48 + 48) = 21,651.
`ASL.W (An)` remains gated `0` after this Release's own implementation
— **sufficiency** confirmed.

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
    releases/R0340_CPU_Instruction_Timing_Tas/ \
    releases/R0341_CPU_Instruction_Timing_Scc/ docs/adr/ \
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
    tests/machine/test_cpu_timing_scc.c
(empty)
```

Confirmed empty, including `include/aminds/am_cpu.h`.
`test_cpu_timing_exposure.c` and `test_cpu_timing_access_count.c` are
**non-empty this time** — the disclosed placeholder-swap correction
(Section 7 of the Release Document), same category as R0327's and
R0338's own precedent.

## No dynamic allocation

```
$ grep -rE '\b(malloc|calloc|realloc|free)\s*\(' src/machine/ src/hal/
(no matches)
```

## Out-of-scope observation, unchanged

`.claude/settings.json` and `CLAUDE.md` remain modified on disk from
the same out-of-scope process noted at R0328-R0341's own Gate 4. Still
not reverted, still not bundled into this Release's commits.

## Result

**PASS.** All 24 TST dispatch rows now publish real `EXACT` timing
data — TST reaches 100% timing-data coverage of its own dispatch-table
surface, closing Table 8-6 entirely (Scc's own disclosed memory-form
gap, R0341, is the table's one standing exception, out of this
milestone's own scope). The mandatory placeholder-swap correction is
disclosed with actual before/after Gate 4 evidence for both necessity
and sufficiency. Bare-Metal Target Validation is Not Applicable (see
`target/NOT_APPLICABLE.md`).
