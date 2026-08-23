# R0340 — Validation Strategy

## Required Host-Side Automated Validation

### `tests/machine/test_cpu_timing_tas.c` (new)

One test per form (8 total), each built from the handler's own
`MASK`/`MATCH` pair, executed, and asserted against
`cpu.last_instruction_timing`, publishing the DOCUMENTED composed
value in every case. 16 checks.

### `tests/machine/test_cpu_timing_access_count.c` (extended)

- `test_match_rows_b8c`: TAS's own Register form, using the ordinary
  `expect_match` mechanism (matches exactly). 2 checks.
- New helper `expect_tas_lock_difference`, mirroring
  `expect_recorded_difference`'s own structure with S-2-accurate
  wording.
- `test_tas_indivisible_lock_exception_list`: all 7 memory forms,
  exhaustively, each confirming the real access is exactly one read
  short of the documented cell (writes identical), citing X-P7. 7
  checks.

## First-run result

**All new checks passed on the first Gate 4 run — 16/16, 2/2, and
7/7 — with zero correction needed.** This is the decisive confirmation
of this Release's own central hypothesis: the uniform, mode-
independent one-read shortfall predicted from direct handler
inspection and corroborated by the AHRM's own primary-source remark
(F-6) matched real instrumented bus behaviour exactly, for every one
of the 7 memory forms, on the first attempt.

## Immediate full-regression check

`cmake --build build --target verify` immediately after implementation,
then again in a clean out-of-tree build directory at Gate 4.

## Zero-diff confirmation

`git diff --stat` on `include/aminds/am_cpu.h`, `include/aminds/am_memory.h`,
`src/machine/am_memory.c`, `include/aminds/am_chipset.h`,
`src/machine/am_chipset.c`, `include/aminds/am_timing.h`,
`src/machine/am_timing.c`, `include/aminds/am_machine.h`,
`src/machine/am_machine.c`, `include/aminds/am_status.h`, `src/hal/`,
`src/bootstrap/`, `releases/` (other than this folder), `docs/adr/`,
`MACHINE_TIMING_MILESTONE_STATE.md`, `tests/machine/test_cpu_timing_move.c`,
`tests/machine/test_cpu_timing_add.c`, `tests/machine/test_cpu_timing_sub.c`,
`tests/machine/test_cpu_timing_and_or.c`, `tests/machine/test_cpu_timing_eor.c`,
`tests/machine/test_cpu_timing_cmp.c`, `tests/machine/test_cpu_timing_addi_subi.c`,
`tests/machine/test_cpu_timing_andi_eori_ori.c`, `tests/machine/test_cpu_timing_cmpi.c`,
`tests/machine/test_cpu_timing_moveq.c`, `tests/machine/test_cpu_timing_addq_subq.c`,
`tests/machine/test_cpu_timing_clr_neg_negx_not.c`,
`tests/machine/test_cpu_timing_nbcd.c`, and
`tests/machine/test_cpu_timing_exposure.c` must all be empty.
**Also explicitly confirmed empty:**
`releases/R0326_CPU_Instruction_Timing_Exposure/specs/instruction_timing_semantics.md`
— R0326's own frozen spec is cited and extended by this batch's own
documents, never edited (Manifest Sec 11.2).

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
