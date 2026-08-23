# R0333 — Validation Strategy

## Required Host-Side Automated Validation

### `tests/machine/test_cpu_timing_addi_subi.c` (new)

One test per form (48 total), each built from the handler's own
`MASK`/`MATCH` pair (EA's own register at bits 2-0; no second register
field, unlike every Table 8-4 mnemonic), executed, and asserted
against `cpu.last_instruction_timing`. 96 checks.

### `tests/machine/test_cpu_timing_access_count.c` (extended)

New function `test_match_rows_b7`: a representative sample (16 of the
48 forms) covering every addressing mode at least once for both ADDI
and SUBI, spread across sizes — following B2/B3's own sampling depth,
since this batch introduces no genuinely ambiguous footnote requiring
B5/B6's own deeper (exhaustive or self-case-exhaustive) treatment.
32 checks.

## First-run result

Both suites passed on their first run — 96/96 and 32/32 — no
correction needed. The `op #,Dn` standalone reading, the
immediate-word-before-EA-extension-word ordering, and the
opcode-encoding convention were all verified against ADDI/SUBI's own
handler code before the generators were written.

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
`tests/machine/test_cpu_timing_cmp.c`, and
`tests/machine/test_cpu_timing_exposure.c` must all be empty.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
