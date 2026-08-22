# R0306 — Test Contribution

**New file:** `tests/machine/test_cpu_movem.c`, 40 checks across 16
test functions. See `specs/validation_strategy.md` for the full
breakdown, including the pre-test-file sanity check via a standalone
debug program.

No pre-existing test file required correction this Release — the
eight new opcode values were confirmed collision-free against the
entire test tree via a proactive grep before the first build attempt,
and both misdecode-regression checks (against EXT.W's own real
opcode and PEA's own opcode) pass, so no "own regression opcode now
real" correction was triggered.
