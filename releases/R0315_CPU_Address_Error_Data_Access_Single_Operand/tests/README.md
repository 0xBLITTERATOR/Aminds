# R0315 — Test Contribution

**New file:** `tests/machine/test_cpu_address_error_single_operand.c`,
18 checks across 7 test functions. See `specs/validation_strategy.md`,
including the dedicated CLR discarded-read-trap test that specifically
exercises the code path the conversion script's own multi-line-
comment bug had missed.

No pre-existing test file required correction for this Release.
