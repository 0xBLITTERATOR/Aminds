# R0337 — Validation Strategy

## Required Host-Side Automated Validation

### `tests/machine/test_cpu_timing_addq_subq.c` (new)

One test per form (52 total), each built from the handler's own
`MASK`/`MATCH` pair (3-bit quick-data field at bits 11-9, EA's own
register at bits 2-0), executed, and asserted against
`cpu.last_instruction_timing`. 104 checks.

### `tests/machine/test_cpu_timing_access_count.c` (extended)

New function `test_match_rows_b7e`: a representative sample (24 of the
52 forms) covering every addressing mode at least once for both
mnemonics, with all four `op #,An` forms measured **exhaustively** —
the batch's own crux claim (the ADDQ-vs-SUBQ Word `op #,An`
asymmetry). 48 checks.

## First-run result

Both suites passed on their first run — 104/104 and 48/48 — no
correction needed. The footnote's own correct reading, the
opcode-encoding convention, and the ADDQ-vs-SUBQ asymmetry were all
confirmed against real handler code before the generators were
written.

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
`tests/machine/test_cpu_timing_moveq.c`, and
`tests/machine/test_cpu_timing_exposure.c` must all be empty.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
