# R0330 — Validation Strategy

## Required Host-Side Automated Validation

### `tests/machine/test_cpu_timing_and_or.c` (new)

One test per form (106 total: 52 AND + 54 OR), each built and asserted
the same way as R0328/R0329's own suites. 212 checks.

### `tests/machine/test_cpu_timing_access_count.c` (extended)

New function `test_match_rows_b4`: 42 forms (21 per mnemonic — `Dn,Dn`
and `#imm,Dn` at every size where the form exists, six addressing-mode
families in both directions, absolute short/long, one PC-relative form
per mnemonic).

## First-run result

Both suites passed on their first run — 212/212 and 84/84 — no
correction needed. The opcode-encoding convention was verified against
AND's and OR's own handler code before the generator was written.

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
and `tests/machine/test_cpu_timing_exposure.c` must all be empty.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
