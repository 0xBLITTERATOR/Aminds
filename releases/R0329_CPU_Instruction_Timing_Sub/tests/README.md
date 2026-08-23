# R0329 — Test Contribution

**New file:** `tests/machine/test_cpu_timing_sub.c` — 78 test functions,
156 checks, all passing on the first run. No test-authoring bug this
time: the opcode-encoding convention R0328 found (register operand
fixed at bits 11-9) was verified against SUB's own handler code before
the generator was written.

**Extended:** `tests/machine/test_cpu_timing_access_count.c` — new
function `test_match_rows_b3`, 26 representative forms, 52 checks, all
passing on the first run.

No other pre-existing test file was touched. All 20,016 checks across
the full `verify` target pass, including the 19,808 from before this
Release plus this Release's own 208 (156 + 52) new checks.
