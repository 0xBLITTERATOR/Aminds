# R0312 — Test Contribution

**New file:** `tests/machine/test_cpu_address_error_add_sub.c`, 21
checks across 7 test functions. See `specs/validation_strategy.md`
for the full breakdown, including the script-correctness check
performed before the real file was touched and the immediate
post-conversion full-regression check (zero failures).

No pre-existing test file required correction for this Release - the
64 converted handlers' own prior test coverage (in `test_cpu_add.c`
and `test_cpu_sub.c`) exclusively used even addresses.
