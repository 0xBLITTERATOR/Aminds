# R0325 — Test Contribution

**Extended in place:** `tests/machine/test_machine_skeleton.c` — the step
test now asserts that `m.timing.cck` starts at 0 and strictly increases
on each step (the monotonic form Gate 2 recommended under condition C7),
instead of the removed `step_count`'s exact counts; every other check is
unchanged, and the suite's own totals are identical before and after
this Release (22 checks in 7 functions). Exact per-step CCK counts live
in `test_timing_master_clock.c`, where the C7 declaration sits — so
R0002's frozen lifecycle test survives the whole Machine Timing
milestone untouched.

**New file:** `tests/machine/test_timing_master_clock.c` — **127 checks
across 19 test functions, all passing on the first run** (no
test-authoring bug in the C suite; the one authoring bug this Release
hit was a CMake `-E echo` parenthesis that aborted the `verify` target —
see the Host-Side validation report). It covers the checks enumerated in
`../specs/validation_strategy.md`: argument/initialisation
validation for both standards; reset semantics and idempotence; PAL line
(227) and frame (312 lines, 70,824 CCK) boundaries; NTSC alternation
(227 on even lines, 228 on odd — the H-1 convention, named in the test
messages where it is load-bearing) and frame boundary (262 lines, 59,605
CCK); multi-frame determinism by `memcmp`; the documentation constants;
machine-level integration (one CCK per `am_machine_step`, reset to the
origin with the standard preserved, `cpu`/`memory`/`chipset` byte-for-
byte unchanged by stepping). One test beyond that list —
`test_machine_runs_one_pal_frame` — asserts the Release Document's own
Section 10 Observable Result directly (70,824 steps → `cck == 70824`,
`frame == 1`, beam back at the origin), so Gate 4 has evidence for it
rather than an argument by composition (Manifest Sec 11.1: the Release
Document outranks the specs).

The composed-machine exact-CCK assertions (one CCK per `am_machine_step`)
encode ADR-0013 Decision 2's clause (i) — "not yet driven by the step" —
and are expected to be revised by the Release that implements clauses
(ii)–(iii); the new test file's header says so (Gate 2 condition C7).

Tests are written before implementation (Manifest Sec 5.5); Francesco
approved the Gate 2 verdict on 2026-08-22.
