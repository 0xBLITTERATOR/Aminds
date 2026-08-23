# R0349 — Test Contribution

**New file:** `tests/machine/test_cpu_timing_miscellaneous.c` — five
test functions, 64 forms, 128 checks. The published `kind` is asserted
by name, so RTR published as `EXACT` rather than `CONVENTION` would
fail.

**Extended:** `tests/machine/test_cpu_timing_access_count.c` — three new
functions (`test_match_rows_b15` with 36 forms plus ILLEGAL,
`test_miscellaneous_prefetch_exception_list` with 21, and
`test_move_from_sr_missing_read_exception_list` with 7) plus a new
helper `expect_move_from_sr_missing_read`. 101 checks.

**No pre-existing test file was modified.**
`tests/machine/test_cpu_timing_exposure.c` is at zero diff — no
placeholder swap was due; `MULU.W (An)` remains gated 0.

**Two placement errors were caught by the suite rather than by
inspection**, and both are worth noting:

- TRAPV's publish first landed on the trap path. Table 8-12's row
  documents the no-trap cost, so it belonged in the V-clear branch.
- CHK's publish was placed before its shared helper's tail call, which
  looked correct for both the in-bounds and out-of-bounds outcomes. A
  **frozen R0326-era test** refuted it: that test asserts CHK leaves
  `am_cpu_t` byte-for-byte unchanged on the *failure* path, and
  `last_instruction_timing` is part of the struct. The helper now takes
  the cell and publishes only in bounds.

All 23,410 checks across the full `verify` target pass — 23,181 from
before this Release plus this Release's own 229 (128 + 101).
