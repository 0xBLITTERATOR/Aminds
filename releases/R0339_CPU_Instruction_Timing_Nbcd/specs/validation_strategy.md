# R0339 — Validation Strategy

## Required Host-Side Automated Validation

### `tests/machine/test_cpu_timing_nbcd.c` (new)

One test per form (8 total), each built from the handler's own
`MASK`/`MATCH` pair, executed, and asserted against
`cpu.last_instruction_timing`. 16 checks.

### `tests/machine/test_cpu_timing_access_count.c` (extended)

New function `test_match_rows_b8b`: all 8 forms, exhaustively — not a
sample, given the small scope. 16 checks.

## First-run result

Both suites passed on their first run — 16/16 and 16/16 — no
correction needed. The composition formula and register-field
convention were confirmed against real handler code before the
generators were written. Unlike R0338, no pre-existing test used NBCD
as a placeholder opcode, so no disclosed correction was needed.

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
`tests/machine/test_cpu_timing_clr_neg_negx_not.c`, and
`tests/machine/test_cpu_timing_exposure.c` must all be empty.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
