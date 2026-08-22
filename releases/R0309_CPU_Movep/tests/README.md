# R0309 — Test Contribution

**New file:** `tests/machine/test_cpu_movep.c`, 33 checks across 13
test functions. See `specs/validation_strategy.md` for the full
breakdown, including the pre-test-file debug-program sanity check and
the self-caught displacement-arithmetic mistake in the mid-transfer-
failure test's own first draft.

No pre-existing test file required correction this Release — the
four new opcode values were confirmed collision-free against the
entire test tree via a proactive grep before the first build attempt,
and the misdecode-regression check against ORI.B's own opcode passes,
so no "own regression opcode now real" correction was triggered.
