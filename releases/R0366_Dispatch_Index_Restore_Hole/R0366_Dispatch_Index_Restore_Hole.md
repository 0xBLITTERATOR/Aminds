# Release R0366
## Closing the Dispatch-Index Restore Hole

**Release ID:** R0366 · **Status:** FROZEN (Gate 5, 2026-08-24)
**Manifest** 1.3 · **Roadmap** 1.3
**Authority:** Francesco's instruction of 2026-08-24 ("direi di fixare
il buco su savestate"), discharging the §24.3 debt ADR-0018 Decision 5
registered, **along the resolution path that ratified ADR names**.
**No new ADR:** ADR-0018 Decision 5 already wrote down both the debt
and this fix ("the resolution path is to build in the dispatcher's
guard instead"), and Gate 2 pass 1 recommended it independently
(Recommendation 5). Implementing a registered resolution path is
discharge, not new architecture.

# 1. The hole, demonstrated rather than argued

R0365 built the dispatch index in `am_cpu_init`, and relied on a real
invariant: `am_cpu_execute_instruction` refuses to run unless
`cpu->initialized` is set, and `am_cpu_init` is the only writer of that
flag in the repository. So "the index is built before the first
dispatch" was a consequence of an already-enforced check.

But `initialized` is an ordinary struct field and **survives a byte
copy**. A savestate or snapshot restore would carry `initialized == 1`
into a process where `am_cpu_init` never ran, leaving the index all
zeros — and **every opcode would return
`AM_ERROR_OPCODE_NOT_IMPLEMENTED` with the CPU untouched**. Legal,
silent, and completely wrong.

The test was written first and run against R0365:

```
[FAIL] *** a CPU restored WITHOUT am_cpu_init executes ...
[FAIL] the NOP really executed - pc advanced by exactly 2
[FAIL] and it published its own EXACT cell ...
=== RESULT: 3 CHECK(S) FAILED ===
```

# 2. The fix

`am_cpu_execute_instruction` now guarantees its own precondition:
if the index is not built, it builds it. `am_cpu_init` still builds it,
which is now an **optimisation** — it front-loads the 26 µs so no
single instruction ever pays it — rather than the guarantee.

# 3. What it costs: nothing measurable

The guard is a load of a static that is 1 for the whole life of the
process after the first call, so it predicts perfectly. R0362's timed
guest, Release, 26,916,013 instructions:

| | wall clock | real Amiga speed |
|---|---|---|
| R0365 (no check) | 0.773 s | 49.139x |
| R0366 (check) | 0.755 / 0.755 / 0.757 s | 50.32x / 50.34x / 50.19x |

The difference is run-to-run variance, and it is inside it in the
favourable direction. **The correctness guarantee is free.**

# 4. Why the test is its own executable

The hole is only observable in a process where the index has never been
built, and a static guard cannot be un-set from a test. Any suite that
has called `am_cpu_init` even once has already closed the window, so no
assertion inside an existing suite could reach it. `test_cpu_dispatch_
restore` therefore contains exactly one test and calls `am_cpu_init`
nowhere — a constraint recorded in the file and in `CMakeLists.txt`,
because a future author adding a second test to it would silently
disarm the check.

# 5. Gate trail

Gate 0/1: this document + specs/. Gate 2: N/A — no new mechanism; the
resolution path is written in a ratified ADR. Gate 3: main session.
Gate 4: the test fails against R0365 and passes against R0366; `verify`
**25,362 [PASS] / 0 [FAIL]** in Debug; `ctest` **121/121** in Release;
zero warnings in both; `k_opcode_table` still byte-identical; zero-diff
on every protected file. Gate 5: frozen 2026-08-24. Target: N/A.

# 6. What this does NOT do

It does not add a savestate feature, and nothing on the Roadmap asks
for one. It removes the trap that a future savestate would have fallen
into — which is the cheaper half of the problem, and the half that is
correct to do now: the trap costs nothing to remove today and would
have been very expensive to find later, because its symptom is a
machine that runs and reports every instruction as unimplemented.
