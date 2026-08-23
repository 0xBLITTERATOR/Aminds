# R0336 — Validation Strategy

## Required Host-Side Automated Validation

### `tests/machine/test_cpu_timing_moveq.c` (new)

Three forms — different destination registers, positive/negative/zero
immediate values — each executed and asserted against
`cpu.last_instruction_timing`, confirming the published cell (`4(1/0)`)
holds regardless of register or immediate value. 6 checks.

### `tests/machine/test_cpu_timing_access_count.c` (extended)

New function `test_match_rows_b7d`: the single MOVEQ form, confirming
real bus access count matches the published cell. 2 checks.

## First-run result

Both suites passed on their first run — 6/6 and 2/2 — no correction
needed. Zero memory access, the absence of an extension word, and the
register-at-bits-11-9 opcode convention were all confirmed against
`handle_moveq`'s own body before the generators were written.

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
and `tests/machine/test_cpu_timing_exposure.c` must all be empty.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
