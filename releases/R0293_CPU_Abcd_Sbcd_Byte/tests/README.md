# R0293 — Test Contribution

**New file:** `tests/machine/test_cpu_abcd_sbcd.c`, 44 checks across
19 test functions, bundling both mnemonics in one file following
`test_cpu_addx_subx.c`'s own precedent. See `specs/validation_strategy.md`
for the full breakdown.

No pre-existing test file required correction this Release — a
proactive grep across the entire `tests/` tree for every one of
ABCD's/SBCD's 4 new MATCH values found zero collisions before the
first build was attempted.
