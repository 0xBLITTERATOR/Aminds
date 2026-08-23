# R0332 — Validation Strategy

## Required Host-Side Automated Validation

### `tests/machine/test_cpu_timing_cmp.c` (new)

One test per form (57 total), each built from the handler's own
`MASK`/`MATCH` pair (destination register — Dn for CMP, An for CMPA —
always at bits 11-9, effective address's own register, when the mode
needs one, always at bits 2-0), executed, and asserted against
`cpu.last_instruction_timing`. 114 checks.

### `tests/machine/test_cpu_timing_access_count.c` (extended)

New function `test_match_rows_b6`: a representative sample (28 of the
57 forms) covering every addressing mode at least once for both CMP
and CMPA, plus every register-direct self case **exhaustively** at
every applicable size (`CMP Dn,Dn` at B/W/L; `CMPA Dn,An` and
`CMPA An,An` at W/L — seven forms) since those carry this batch's own
crux claim (the absent `**` bump marker). 56 checks.

## First-run result

Both suites passed on their first run — 114/114 and 56/56 — no
correction needed. The opcode-encoding convention and the "no bump"
reading were both verified against CMP/CMPA's own handler code before
the generators were written.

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
and `tests/machine/test_cpu_timing_exposure.c` must all be empty.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
