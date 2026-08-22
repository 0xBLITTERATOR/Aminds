# R0292 — Test Contribution

**New file:** `tests/machine/test_cpu_addx_subx.c`, 62 checks across
26 test functions, bundling both mnemonics in one file following
`test_cpu_bsr_rts.c`'s own precedent. See `specs/validation_strategy.md`
for the full breakdown.

No pre-existing test file required correction this Release — a
proactive grep across the entire `tests/` tree for every one of
ADDX's/SUBX's 12 new MATCH values found zero collisions before the
first build was attempted.
