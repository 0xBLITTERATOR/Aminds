# R0311 — Test Contribution

**New file:** `tests/machine/test_cpu_address_error_data.c`, 22 checks
across 8 test functions. See `specs/validation_strategy.md` for the
full breakdown, including the immediate post-implementation
full-regression check (zero failures, unlike R0310's own two).

No pre-existing test file required correction for this Release — the
four converted handlers' own prior test coverage (in `test_cpu_
move.c` and elsewhere) exclusively used even addresses.
