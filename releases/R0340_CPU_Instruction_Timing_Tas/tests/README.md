# R0340 — Test Contribution

**New file:** `tests/machine/test_cpu_timing_tas.c` — 8 test
functions, 16 checks, all passing on the first run, publishing the
documented composed values exactly as printed.

**Extended:** `tests/machine/test_cpu_timing_access_count.c`:
- `test_match_rows_b8c` — TAS's own Register form (2 checks, matches
  exactly, no lock-cycle involved).
- New helper `expect_tas_lock_difference`, distinct from the existing
  S-1-specific `expect_recorded_difference`.
- `test_tas_indivisible_lock_exception_list` — all 7 memory forms,
  exhaustively (7 checks), confirming a uniform one-read shortfall
  against the documented figure, registered as exception-list entry
  X-P7 / disclosed simplification S-2.

All 25 new checks passed on the first Gate 4 run — no correction
needed. This is the decisive confirmation that the hypothesis (TAS's
own indivisible bus lock, not modeled here, corroborated by the AHRM's
own F-6 finding) predicted real bus behaviour correctly before a
single test was run.

No other pre-existing test file was touched. All 21,435 checks across
the full `verify` target pass, including the 21,410 from before this
Release plus this Release's own 25 (16 + 9) new checks.
