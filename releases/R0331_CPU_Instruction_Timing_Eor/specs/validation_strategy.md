# R0331 — Validation Strategy

## Required Host-Side Automated Validation

### `tests/machine/test_cpu_timing_eor.c` (new)

One test per form (24 total), each built from the handler's own
`MASK`/`MATCH` pair (Dn source always at bits 11-9, destination's own
register — if any — always at bits 2-0), executed, and asserted
against `cpu.last_instruction_timing`. 48 checks.

### `tests/machine/test_cpu_timing_access_count.c` (extended)

New function `test_match_rows_b5`: **all 24 forms**, exhaustively —
the one deliberate departure from B2-B4's own representative-sample
practice, justified by this batch's own genuine interpretive risk
(Section 4 of the semantics spec). 48 checks.

## First-run result

Both suites passed on their first run — 48/48 and 48/48 — no
correction needed. The opcode-encoding convention and the `***`-cell
interpretation were both verified against EOR's own handler code
before the generators were written.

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
`tests/machine/test_cpu_timing_and_or.c`, and
`tests/machine/test_cpu_timing_exposure.c` must all be empty.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
