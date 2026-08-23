# R0342 — Validation Strategy

## Required Host-Side Automated Validation

### `tests/machine/test_cpu_timing_tst.c` (new)

One test per form (24 total: 8 addressing modes × 3 sizes), each
executed and asserted against `cpu.last_instruction_timing`. 48
checks.

### `tests/machine/test_cpu_timing_access_count.c` (extended)

New function `test_match_rows_b8e`: all 24 forms, exhaustively — real
bus access matches the documented, published cell exactly at every
form. 48 checks. Also carries the disclosed placeholder-swap
correction (one call site, `test_an_unattached_form_is_measured_and_recorded`).

### `tests/machine/test_cpu_timing_exposure.c` (the disclosed correction)

Three call sites (`test_an_unattached_form_reports_unavailable`,
`test_an_unattached_trapped_form_reports_unavailable`,
`test_publication_is_deterministic`) swapped from `TST.W` to
`ASL.W (An)`, per R0341's own Section 15 reservation.

## Sequencing: implement first, then observe the predicted failure

Per R0338's own "fail first, understand why, fix, re-verify"
discipline: TST's own 24 rows were fully implemented and tested BEFORE
the placeholder swap. Gate 4 was run in the clean `build_gate4_r0342`
tree at that point and genuinely failed:

- `test_an_unattached_form_reports_unavailable` — FAILED
- `test_an_unattached_trapped_form_reports_unavailable` — FAILED
- `test_an_unattached_form_is_measured_and_recorded` — FAILED
- `test_publication_is_deterministic` — did not fail (its own
  assertion does not depend on which form is un-attached), comment
  and opcode corrected for factual accuracy only

The swap was then applied (Section 8 of
`instruction_timing_tst_semantics.md`) and Gate 4 was re-run in the
same clean tree: 0 failures, 21,651 checks passing, confirming both
necessity and sufficiency (`ASL.W (An)` remains gated 0 afterward).

## First-run result (the 24 TST forms themselves)

Both new/extended suites passed on their first run — 48/48 and
48/48 — no correction needed for TST's own data. Gate 0's own analysis
(size-invariant register cost, no Long-doubling, confirmed by direct
code inspection before any generator was written) predicted a clean
match at every form, and the instrumented cross-check confirmed it
exactly.

## Immediate full-regression check

`cmake --build build --target verify` immediately after implementation
(pre-swap, to observe the predicted failure), then again after the
swap, then a third time in a clean out-of-tree build directory at
Gate 4.

## Zero-diff confirmation

`git diff --stat` on `include/aminds/am_cpu.h`, `include/aminds/am_memory.h`,
`src/machine/am_memory.c`, `include/aminds/am_chipset.h`,
`src/machine/am_chipset.c`, `include/aminds/am_timing.h`,
`src/machine/am_timing.c`, `include/aminds/am_machine.h`,
`src/machine/am_machine.c`, `include/aminds/am_status.h`, `src/hal/`,
`src/bootstrap/`, `releases/` (other than this folder), `docs/adr/`,
`tests/machine/test_cpu_timing_move.c`,
`tests/machine/test_cpu_timing_add.c`, `tests/machine/test_cpu_timing_sub.c`,
`tests/machine/test_cpu_timing_and_or.c`, `tests/machine/test_cpu_timing_eor.c`,
`tests/machine/test_cpu_timing_cmp.c`, `tests/machine/test_cpu_timing_addi_subi.c`,
`tests/machine/test_cpu_timing_andi_eori_ori.c`, `tests/machine/test_cpu_timing_cmpi.c`,
`tests/machine/test_cpu_timing_moveq.c`, `tests/machine/test_cpu_timing_addq_subq.c`,
`tests/machine/test_cpu_timing_clr_neg_negx_not.c`,
`tests/machine/test_cpu_timing_nbcd.c`, `tests/machine/test_cpu_timing_tas.c`,
and `tests/machine/test_cpu_timing_scc.c` must all be empty.
`test_cpu_timing_exposure.c` and `test_cpu_timing_access_count.c` are
EXPECTED to be non-empty this time — the disclosed correction.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
