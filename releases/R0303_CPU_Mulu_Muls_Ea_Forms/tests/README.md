# R0303 — Test Contribution

**Extended file (not forked):** `tests/machine/test_cpu_mulu_muls.c`,
67 new checks across 21 new test functions (101 checks total),
following `test_cpu_chk.c`'s own Dn,Dn-then-memory-forms growth
pattern (R0298 -> R0299). See `specs/validation_strategy.md` for the
full breakdown.

No pre-existing test file required correction this Release — the
twenty new opcode values were confirmed collision-free against the
entire test tree via a proactive grep before the first build attempt,
so no "own regression opcode now real" correction was triggered.
