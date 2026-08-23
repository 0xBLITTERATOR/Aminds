# R0351 — Test Contribution

**New file:** `tests/machine/test_cpu_timing_mul_div.c` — four test
functions, 48 forms, 96 checks, first-run clean. Asserts the published
`kind` by name, so a MULU row published as `MAXIMUM` or a DIVS row
published as `EXACT` would fail.

**Rewritten (disclosed):** four call sites across
`tests/machine/test_cpu_timing_exposure.c` (3) and
`test_cpu_timing_access_count.c` (1). The placeholder these tests used
has retired with **no successor** — there is no un-attached form left to
move to — so the assertions were inverted rather than retargeted. See
the Release Document Section 3.

The most telling of the four:
`test_an_unattached_form_is_measured_and_recorded` became
`test_the_last_placeholder_now_matches`. It used to measure a form and
deliberately assert nothing about a documented cell, because none
existed; now the measurement is compared against one. That single change
is the campaign in miniature.

All 23,523 checks across the full `verify` target pass — 23,426 from
before this Release plus this Release's own 97.
