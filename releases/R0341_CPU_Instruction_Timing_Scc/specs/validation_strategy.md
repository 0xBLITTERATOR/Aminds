# R0341 — Validation Strategy

## Required Host-Side Automated Validation

### `tests/machine/test_cpu_timing_scc.c` (new)

One test per reachable form (30 total: 16 conditions × 2 outcomes,
minus ST's own unreachable "false" and SF's own unreachable "true"),
each constructing the SR flags needed to force the specific outcome,
executed, and asserted against `cpu.last_instruction_timing`. 60
checks.

### `tests/machine/test_cpu_timing_access_count.c` (extended)

New function `test_match_rows_b8d`: all 30 reachable forms,
exhaustively — real bus access matches the documented, published cell
exactly at every form. 60 checks.

## First-run result

Both suites passed on their first run — 60/60 and 60/60 — no
correction needed. Gate 0's own analysis (zero memory access
regardless of outcome, confirmed by direct code inspection before any
generator was written) predicted a clean match at every form, and the
instrumented cross-check confirmed it exactly.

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
`tests/machine/test_cpu_timing_nbcd.c`, `tests/machine/test_cpu_timing_tas.c`,
and `tests/machine/test_cpu_timing_exposure.c` must all be empty.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
