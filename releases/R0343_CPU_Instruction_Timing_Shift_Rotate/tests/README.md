# R0343 — Test Contribution

**New file:** `tests/machine/test_cpu_timing_shift_rotate.c` — 24 test
functions, 364 checks, all passing on the first run.

**Extended:** `tests/machine/test_cpu_timing_access_count.c` — new
function `test_match_rows_b9` (268 checks, all passing on the first
run); plus one call site carrying the disclosed placeholder-swap
correction.

**Corrected (disclosed):** `tests/machine/test_cpu_timing_exposure.c` —
three call sites swapped from `ASL.W (An)` to `CMPM.W (An)+,(An)+`.
Confirmed necessary by an actual pre-swap Gate 4 failure and
sufficient by a post-swap pass with `CMPM.W` still gated 0. A **word**
memory form was required: the trapped-form test needs an operand
access that really faults at an odd address, which a byte form never
does.

All 22,283 checks across the full `verify` target pass — 21,651 from
before this Release plus this Release's own 632 (364 + 268).
