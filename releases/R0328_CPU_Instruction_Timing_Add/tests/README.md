# R0328 — Test Contribution

**New file:** `tests/machine/test_cpu_timing_add.c` — 77 test functions,
154 checks. First run found and fixed a genuine test-authoring bug (12
failures from reusing MOVE's own register-field convention, which does
not hold for ADD's own encoding — see `specs/validation_strategy.md`
and the release document's Gate 3 note); after the fix, all 154 checks
passed.

**Extended:** `tests/machine/test_cpu_timing_access_count.c` — new
function `test_match_rows_b2`, 26 representative forms including both
triggers of Table 8-4's `**` register-direct/immediate bump rule at
every size, 52 checks, all passing on the first run (after the same
opcode-construction fix was applied).

No other pre-existing test file was touched. All 19,808 checks across
the full `verify` target pass, including the 19,602 from before this
Release plus this Release's own 206 (154 + 52) new checks.
