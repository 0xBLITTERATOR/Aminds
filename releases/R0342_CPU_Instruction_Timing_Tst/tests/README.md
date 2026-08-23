# R0342 — Test Contribution

**New file:** `tests/machine/test_cpu_timing_tst.c` — 24 test
functions, 48 checks, all passing on the first run.

**Extended:** `tests/machine/test_cpu_timing_access_count.c` — new
function `test_match_rows_b8e`, all 24 forms exhaustively (48 checks,
all passing on the first run); plus one call site
(`test_an_unattached_form_is_measured_and_recorded`) carrying the
disclosed placeholder-swap correction (Section 7 of the Release
Document).

**Corrected (disclosed):** `tests/machine/test_cpu_timing_exposure.c`
— three call sites (`test_an_unattached_form_reports_unavailable`,
`test_an_unattached_trapped_form_reports_unavailable`,
`test_publication_is_deterministic`) swapped from `TST.W` to
`ASL.W (An)`, the successor R0341's own Section 15 reserved in
advance. Confirmed necessary by an actual pre-swap Gate 4 failure (2
of the 3 hard-fail; the third's own comment goes stale without
failing), and confirmed sufficient by a post-swap Gate 4 pass with
`ASL.W (An)` still gated 0.

All 21,651 checks across the full `verify` target pass, including the
21,555 from before this Release plus this Release's own 96 (48 + 48)
new checks.
