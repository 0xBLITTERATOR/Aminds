# R0338 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-23
**Gate:** 4 — Dual-Layer Validation (Host-Side only; Target N/A)

Every figure below was produced by the orchestrating session re-running
the configure, build and suites itself, in a clean out-of-tree build
directory (`build_gate4_r0338`, removed after use).

## Build

```
$ rm -rf build_gate4_r0338
$ cmake -S . -B build_gate4_r0338 -DCMAKE_BUILD_TYPE=Debug   # rc 0
$ cmake --build build_gate4_r0338 --target verify             # rc 0 (after correction; see below)
```

Clean configure and build from scratch: **0 `warning:` lines, 0
`error:` lines** (both before and after the correction — the failures
below are test assertion failures, not build failures).

## First run — 2 pre-existing check failures, correctly attributed

The very first Gate 4 run of this Release's own implementation
produced **2 `[FAIL]`** lines, both in `test_cpu_timing_exposure.c`:
`test_an_unattached_form_reports_unavailable` and
`test_an_unattached_trapped_form_reports_unavailable`. Both used
`CLR.W` as their own worked example of a still-un-attached
(`UNAVAILABLE`) form — this Release's own implementation had just
flipped CLR's own row gates to `1u`, so the example genuinely stopped
being un-attached. This was diagnosed immediately as the correct,
expected consequence of this Release's own scope (not a defect in the
new constants or handlers), and traced to the exact precedent
`test_cpu_timing_exposure.c` itself already documents from R0327 (the
`MOVE.L (An),Dn` swap, made for the identical reason when B1 attached
it).

A further grep across the test tree found **one more** occurrence not
yet caught by the same Gate 4 run —
`test_an_unattached_form_is_measured_and_recorded` in
`test_cpu_timing_access_count.c` — plus one non-failing but now
factually stale comment (`test_publication_is_deterministic`'s own
mixed sequence, which does not assert on the specific published
`kind` and so did not fail, but described `CLR.W` as "an UNAVAILABLE
form" in its own check message, which was no longer true). All four
were corrected in the same pass, swapping to `TST.W` (confirmed still
gated `0` after this Release's own scope).

## Second run — no correction needed

After the swap, a clean rebuild produced **0 `[FAIL]`** across all
21,378 checks, including all four corrected assertions passing on
`TST.W`.

## First-run results for this Release's own new suites — no correction needed

`test_cpu_timing_clr_neg_negx_not.c` (192 checks) and the sampled
`test_match_rows_b8` extension to `test_cpu_timing_access_count.c` (64
checks, 32 of the 96 forms) both passed on their first run, in both
Gate 4 passes.

## Full Regression (final, post-correction)

- **21,378 `[PASS]`, 0 `[FAIL]`.**
- **103 suite "ALL CHECKS PASSED" banners.**
- `rc 0`.

21,122 (R0337's own baseline) + 256 new checks (192 + 64) = 21,378.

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
    releases/R0337_CPU_Instruction_Timing_Addq_Subq/ docs/adr/ \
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
    tests/machine/test_cpu_timing_addq_subq.c
(empty)

$ git diff --stat tests/machine/test_cpu_timing_exposure.c
 tests/machine/test_cpu_timing_exposure.c | 32 ++++++++++++++++++++------------
 1 file changed, 20 insertions(+), 12 deletions(-)
```

`include/aminds/am_cpu.h`'s own diff is confirmed empty.
`test_cpu_timing_exposure.c`'s own diff is the disclosed correction,
reviewed in full — every change is an opcode/comment swap
(`CLR.W`→`TST.W`), no assertion logic changed.

## No dynamic allocation

```
$ grep -rE '\b(malloc|calloc|realloc|free)\s*\(' src/machine/ src/hal/
(no matches)
```

## Out-of-scope observation, unchanged

`.claude/settings.json` and `CLAUDE.md` remain modified on disk from
the same out-of-scope process noted at R0328-R0337's own Gate 4. Still
not reverted, still not bundled into this Release's commits.

## Result

**PASS.** All 96 CLR.B/W/L, NEG.B/W/L, NEGX.B/W/L, and NOT.B/W/L
dispatch rows now publish real, doubly-verified `EXACT` timing data —
these four mnemonics reach 100% timing-data coverage of their own
existing dispatch-table surface. The disclosed correction
(`CLR.W`→`TST.W` in three pre-existing tests) is applied, confirmed
necessary, and confirmed sufficient. Bare-Metal Target Validation is
Not Applicable (see `target/NOT_APPLICABLE.md`).
