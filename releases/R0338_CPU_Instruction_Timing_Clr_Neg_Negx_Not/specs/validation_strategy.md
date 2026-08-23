# R0338 — Validation Strategy

## Required Host-Side Automated Validation

### `tests/machine/test_cpu_timing_clr_neg_negx_not.c` (new)

One test per form (96 total), each built from the handler's own
`MASK`/`MATCH` pair (single register field at bits 2-0), executed, and
asserted against `cpu.last_instruction_timing`. 192 checks.

### `tests/machine/test_cpu_timing_access_count.c` (extended)

New function `test_match_rows_b8`: a representative sample (32 of the
96 forms) covering every addressing mode at least once for all four
mnemonics, spread across sizes. 64 checks.

### Disclosed correction: `test_cpu_timing_exposure.c` and `test_cpu_timing_access_count.c`

Three pre-existing tests using `CLR.W` as their own worked "still
un-attached form" example were swapped to `TST.W` (confirmed still
gated `0` after this Release). No new checks; the same checks now
exercise a different, still-valid opcode.

## First-run result

Both new suites passed on their first run — 192/192 and 64/64. The
disclosed correction's own three tests **failed on the first Gate 4
run** (as expected — CLR.W's own row gate had just flipped to `1u` by
this Release's own implementation work), confirming the correction was
genuinely necessary rather than precautionary; after the TST.W swap,
all three passed cleanly on the second run.

## Immediate full-regression check

`cmake --build build --target verify` immediately after implementation
(which surfaced the three pre-existing failures), then again after
applying the disclosed correction, then a third time in a clean
out-of-tree build directory at Gate 4 to confirm.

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
`tests/machine/test_cpu_timing_addq_subq.c` must all be empty.
`tests/machine/test_cpu_timing_exposure.c` is EXPECTED to show a diff
— the disclosed correction — and its diff was reviewed in full, not
merely confirmed non-empty.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
