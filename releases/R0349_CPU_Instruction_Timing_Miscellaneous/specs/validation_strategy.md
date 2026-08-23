# R0349 — Validation Strategy

## Required Host-Side Automated Validation

### `tests/machine/test_cpu_timing_miscellaneous.c` (new)

Five functions grouped by family, 64 forms, 128 checks. The published
`kind` is asserted by name, so RTR published as `EXACT` would fail.

### `tests/machine/test_cpu_timing_access_count.c` (extended)

- `test_match_rows_b15` — 36 matching forms plus ILLEGAL, the latter
  asserted against X-P2 with the reasoning recorded in the test itself.
- `test_miscellaneous_prefetch_exception_list` — 21 forms, X-P13,
  reusing `expect_recorded_difference`.
- `test_move_from_sr_missing_read_exception_list` — 7 forms, X-P14,
  with a **new** helper whose message names the CLR contrast rather
  than S-1.

101 checks.

## Two placement errors caught by tests, not inspection

**TRAPV** — the publish first landed on the trap path; Table 8-12's row
is the no-trap cost. Gate 4 failed and it was moved.

**CHK** — publishing before the shared helper's tail call looked
correct for both outcomes, and a **frozen R0326-era test** refuted it:
it asserts CHK leaves `am_cpu_t` byte-for-byte unchanged on the failure
path, and `last_instruction_timing` is part of that struct. The helper
now takes the cell and publishes only in bounds. This is the second
time in the campaign that a frozen whole-struct comparison has caught a
publication-placement mistake, and it is the reason those comparisons
are worth their maintenance cost.

## Why S-4 got its own helper

The deficit shape is identical to X-P13's, so
`expect_recorded_difference` would have compiled and passed. Its
message names S-1's fetch-ahead, which is the wrong cause: the read is
missing because `handle_move_sr_dest_*` does not perform the
destination read that `handle_clr_*` deliberately does. Using it would
have written a false attribution into seven assertion messages — the
same reasoning that gave TAS (R0340) and MOVEM (R0347) their own
helpers.

## Zero-diff confirmation

`git diff --stat` on `include/aminds/am_cpu.h`, the other machine
headers and sources, `src/hal/`, `src/bootstrap/`, `releases/` (other
than this folder), `docs/adr/`,
`tests/machine/test_cpu_timing_exposure.c` and every prior
`tests/machine/test_cpu_timing_*.c` suite must be empty. No placeholder
swap is due.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
