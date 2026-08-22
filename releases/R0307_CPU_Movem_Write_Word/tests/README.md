# R0307 — Test Contribution

**New file:** `tests/machine/test_cpu_movem_write.c`, 39 checks
across 14 test functions. See `specs/validation_strategy.md` for the
full breakdown, including the two pre-test-file debug-program sanity
checks (one of which caught its own setup error before any test
assertion was written).

No pre-existing test file required correction this Release — the six
new opcode values were confirmed collision-free against the entire
test tree via a proactive grep before the first build attempt, and
both misdecode-regression checks (against EXT.W's own real opcode and
the read direction's own rows) pass, so no "own regression opcode now
real" correction was triggered.
