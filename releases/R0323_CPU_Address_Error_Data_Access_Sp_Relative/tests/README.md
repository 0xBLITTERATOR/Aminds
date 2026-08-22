# R0323 — Test Contribution

**New file:** `tests/machine/test_cpu_address_error_sp_relative.c`,
20 checks across 7 test functions. See `specs/validation_strategy.md`.

**Corrected files** (odd-value migration, NOT new coverage):
`tests/machine/test_cpu_exception.c` and `tests/machine/
test_cpu_rtr.c` - one odd `ssp`/`usp` value each, moved to the
nearest even out-of-Memory-range address. No test COUNT changed;
only the literal address values, preserving each test's own actual
intent (a genuine bounds failure).
