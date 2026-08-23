# R0335 — Validation Strategy

## Required Host-Side Automated Validation

### `tests/machine/test_cpu_timing_cmpi.c` (new)

One test per form (24 total), each built from the handler's own
`MASK`/`MATCH` pair (EA's own register at bits 2-0, no second register
field), executed, and asserted against `cpu.last_instruction_timing`.
48 checks.

### `tests/machine/test_cpu_timing_access_count.c` (extended)

New function `test_match_rows_b7c`: a representative sample (9 of the
24 forms) covering every addressing mode at least once, spread across
sizes, explicitly confirming `w=0` throughout (CMPI's own read-only
`op #,M` shape) against real bus behaviour. 18 checks.

## First-run result

Both suites passed on their first run — 48/48 and 18/18 — no
correction needed. The read-only `op #,M` shape and CMPI's own Long
`#,Dn` value were both confirmed against real handler code and the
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
`tests/machine/test_cpu_timing_andi_eori_ori.c`, and
`tests/machine/test_cpu_timing_exposure.c` must all be empty.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
