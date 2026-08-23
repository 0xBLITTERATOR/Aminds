# R0329 — Validation Strategy

## Required Host-Side Automated Validation

### `tests/machine/test_cpu_timing_sub.c` (new)

One test per form (78 total), each: build the opcode from the
handler's own `MASK`/`MATCH` pair (register operand always at bits
11-9, EA's own register always at bits 2-0 — verified against SUB's
own code before writing this suite, see semantics spec Sec 5), execute,
and assert `cpu.last_instruction_timing == { EXACT, n, r, w }`. 156
checks.

### `tests/machine/test_cpu_timing_access_count.c` (extended)

New function `test_match_rows_b3`: 26 forms, the same shape as B2's own
sample (`Dn,Dn` and `#imm,Dn` at all three sizes; six addressing-mode
families in both directions; absolute short/long; PC-relative; four
SUBA source modes).

## First-run result

Both suites passed on their first run — 156/156 and 52/52 — with no
correction needed. Unlike R0328, the opcode-encoding convention was
verified against SUB's own handler code before the test generator was
written (Section 5 of the semantics spec), not discovered by a failing
run.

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
`tests/machine/test_cpu_timing_add.c`, and
`tests/machine/test_cpu_timing_exposure.c` must all be empty.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
