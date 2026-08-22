# R0322 — Test Contribution

**New file:** `tests/machine/test_cpu_address_error_movem.c`, 12
checks across 4 test functions. See `specs/validation_strategy.md`,
including the central "caller does not advance pc after the helper's
own trap" proof.

No pre-existing test file required correction for this Release -
R0306's/R0307's/R0308's own original MOVEM suites remain fully
passing, unmodified.
