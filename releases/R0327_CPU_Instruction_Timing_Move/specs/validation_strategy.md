# R0327 — Validation Strategy

## Required Host-Side Automated Validation

### `tests/machine/test_cpu_timing_move.c` (new)

One test per form (76 total), each: build the opcode from the
handler's own `MASK`/`MATCH` pair (`include/aminds/am_cpu.h`, unmodified
by this Release), set up the minimum register/memory state the
addressing mode needs (Section 6 of the semantics spec), execute, and
assert `cpu.last_instruction_timing == { EXACT, n, r, w }` for the
independently-transcribed cell named in the test's own comment (table,
row, column). 152 checks (execute-succeeds + timing-matches, per form).

### `tests/machine/test_cpu_timing_access_count.c` (extended)

New function `test_match_rows_b1`: 21 forms (one per addressing-mode
family, both directions where the family has one, plus MOVEA — the
exact list in the semantics spec Sec 8), each using the existing
`seed_instruction`/`counters_reset`/`expect_match` helpers to assert the
handler's actual word bus cycles equal what it published. 42 checks
(execute-succeeds + expect_match, per form).

### `tests/machine/test_cpu_timing_exposure.c` (one disclosed correction)

`test_an_unattached_trapped_form_reports_unavailable` used `MOVE.L
(An),Dn` as its example of a gated-0 form whose Address-Error entry is
masked to `UNAVAILABLE`. This batch attaches that row, so the example
no longer demonstrates masking (its gate is now `1u`). Replaced with
`CLR.W (An)` — Table 8-6, batch B4, still gated `0u` — same trap setup
(odd `A0`), same assertions. The change is disclosed in the test file
itself and here; it is not a silent edit of a frozen suite.

## Immediate full-regression check

`cmake --build build --target verify` immediately after implementation,
then again in a clean out-of-tree build directory at Gate 4: all
pre-existing suites unchanged and passing, both new/extended suites
passing, `check_no_dynamic_allocation.sh` passing.

## Zero-diff confirmation

`git diff --stat` on `include/aminds/am_cpu.h`, `include/aminds/am_memory.h`,
`src/machine/am_memory.c`, `include/aminds/am_chipset.h`,
`src/machine/am_chipset.c`, `include/aminds/am_timing.h`,
`src/machine/am_timing.c`, `include/aminds/am_machine.h`,
`src/machine/am_machine.c`, `include/aminds/am_status.h`, `src/hal/`,
`src/bootstrap/`, `releases/` (other than this folder), `docs/adr/`, and
`MACHINE_TIMING_MILESTONE_STATE.md` must all be empty.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
