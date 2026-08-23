# R0334 — Validation Strategy

## Required Host-Side Automated Validation

### `tests/machine/test_cpu_timing_andi_eori_ori.c` (new)

One test per form (72 total), each built from the handler's own
`MASK`/`MATCH` pair (EA's own register at bits 2-0, no second register
field — R0333's own convention, reused), executed, and asserted
against `cpu.last_instruction_timing`. 144 checks.

### `tests/machine/test_cpu_timing_access_count.c` (extended)

New function `test_match_rows_b7b`: a representative sample (23 of the
72 forms) covering every addressing mode at least once for all three
mnemonics, spread across sizes, and explicitly including `ANDI.L #,Dn`
— the batch's own crux value, measured directly against real bus
behaviour rather than only argued from the printed table text. 46
checks.

## First-run result

Both suites passed on their first run — 144/144 and 46/46 — no
correction needed. The ANDI Long `#,Dn` discrepancy and the Table 8-12
CCR/SR exclusion were both confirmed against real handler code and the
primary source text before the generators were written.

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
and `tests/machine/test_cpu_timing_exposure.c` must all be empty.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
