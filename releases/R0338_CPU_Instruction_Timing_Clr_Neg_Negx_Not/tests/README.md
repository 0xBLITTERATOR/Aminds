# R0338 — Test Contribution

**New file:** `tests/machine/test_cpu_timing_clr_neg_negx_not.c` — 96
test functions, 192 checks, all passing on the first run.

**Extended:** `tests/machine/test_cpu_timing_access_count.c` — new
function `test_match_rows_b8`, a representative sample of 32 of the 96
forms (64 checks, all passing on the first run) covering every
addressing mode at least once for all four mnemonics, spread across
sizes.

**Disclosed correction (not a new check, an opcode swap):**
`test_cpu_timing_exposure.c` (`test_an_unattached_form_reports_unavailable`,
`test_an_unattached_trapped_form_reports_unavailable`, and
`test_publication_is_deterministic`'s own mixed sequence) and
`test_cpu_timing_access_count.c`
(`test_an_unattached_form_is_measured_and_recorded`) all used `CLR.W`
as their own worked "still un-attached form" example; this Release
attaches CLR, so all four uses were swapped to `TST.W`. These three
tests FAILED on the first Gate 4 run before the swap, confirming the
correction was genuinely necessary; all passed after.

No other pre-existing test file was touched. All 21,378 checks across
the full `verify` target pass, including the 21,122 from before this
Release plus this Release's own 256 (192 + 64) new checks (the
disclosed correction changes no check count).
