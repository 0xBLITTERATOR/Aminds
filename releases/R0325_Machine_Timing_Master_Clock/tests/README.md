# R0325 — Test Contribution (planned; Gate 3 not started)

**Extended in place:** `tests/machine/test_machine_skeleton.c` — the step
test reads `m.timing.cck` (0 → 1 → 3) instead of the removed
`step_count`; every other check unchanged.

**New file:** `tests/machine/test_timing_master_clock.c` — the checks
enumerated in `../specs/validation_strategy.md`: argument/initialisation
validation for both standards; reset semantics and idempotence; PAL line
(227) and frame (312 lines, 70,824 CCK) boundaries; NTSC alternation
(227 on even lines, 228 on odd — the H-1 convention, named in the test
messages where it is load-bearing) and frame boundary (262 lines, 59,605
CCK); multi-frame determinism by `memcmp`; the documentation constants;
machine-level integration (one CCK per `am_machine_step`, reset to the
origin with the standard preserved, `cpu`/`memory`/`chipset` byte-for-
byte unchanged by stepping).

The composed-machine exact-CCK assertions (one CCK per `am_machine_step`)
encode ADR-0013 Decision 2's clause (i) — "not yet driven by the step" —
and are expected to be revised by the Release that implements clauses
(ii)–(iii); the new test file's header says so (Gate 2 condition C7).

Tests are written before implementation (Manifest Sec 5.5); Francesco
approved the Gate 2 verdict on 2026-08-22.
