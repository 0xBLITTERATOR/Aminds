# R0308 — Test Contribution

**New file:** `tests/machine/test_cpu_movem_long.c`, 47 checks across
18 test functions. See `specs/validation_strategy.md` for the full
breakdown, including the two pre-test-file debug-program sanity
checks and the targeted write-order proof for predecrement's own
split-word write.

No pre-existing test file required correction this Release — the
fourteen new opcode values were confirmed collision-free against the
entire test tree via a proactive grep before the first build attempt,
and both misdecode-regression checks (against MOVEM.W's own rows and
EXT.L's own real opcode) pass, so no "own regression opcode now real"
correction was triggered.
