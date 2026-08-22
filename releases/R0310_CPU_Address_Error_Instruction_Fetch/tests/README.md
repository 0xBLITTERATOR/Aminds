# R0310 — Test Contribution

**New file:** `tests/machine/test_cpu_address_error.c`, 26 checks
across 11 test functions. See `specs/validation_strategy.md` for the
full breakdown, including the pre-test-file debug-program sanity
check and the immediate post-implementation full-regression check
that surfaced two genuine pre-existing regressions before any new
test was even written.

**Corrected file** (odd-`pc` migration, NOT new coverage):
`tests/machine/test_cpu_addx_subx.c` — `test_subx_b_preserves_upper_
bits` and `test_subx_w_preserves_upper_bits` each moved their own
opcode's placement address from an arbitrary odd `pc` to the nearest
even one. No test COUNT changed; only the literal address values.

A proactive scan of the entire test suite for odd `cpu.pc`
assignments confirmed no other pre-existing test required correction
— the one other occurrence found (`test_cpu_exception.c`) calls
`am_cpu_raise_exception` directly, bypassing `am_cpu_execute_
instruction` entirely.
