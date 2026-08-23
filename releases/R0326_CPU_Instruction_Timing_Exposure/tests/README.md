# R0326 — Test Contribution (planned; Gate 3 not started)

No test has been written yet: R0326 is at the end of its design phase
(Gates 0–1 complete on Fable under the design-phase override; Gate 2 not
yet run). Acceptance tests are written **before** implementation at
Gate 3 (Manifest Sec 5.5), from `../specs/validation_strategy.md`, which
enumerates them item by item.

Planned new files (no pre-existing test file is modified — the frozen
regression passing **unmodified** is itself this Release's largest
acceptance criterion):

- `tests/machine/test_cpu_timing_exposure.c` — the
  `last_instruction_timing` contract: init/reset semantics, the full
  proof-set matrix of forms × outcomes × kinds (EXACT / MAXIMUM /
  CONVENTION / UNAVAILABLE / NONE), freshness (a stale value can never
  present as current), failure-path untouchedness (full-struct
  compares), determinism, the no-padding `sizeof` guard, and the
  interrupt primitive's deliberate non-publication (H-6 exclusion).
- `tests/machine/test_cpu_timing_access_count.c` — the
  actual-vs-documented cross-check inherited from R0325's Gate 2
  record: linked with GNU `--wrap` interposition on the six
  `am_memory_*` accessors, counting word-equivalent bus cycles
  (`read32`/`write32` = two — ADR-0013 3(a)), asserting equality with
  the documented `r`/`w` for match forms and the recorded
  expected-actual for every exception-list entry (X-P1…X-P6, X-C1,
  X-C2), each named in its message. The instrument lives entirely in
  the test binary — no machine source is touched (Manifest Sec 15.7).

Every expected value is independently transcribed from F-10 by the test
author (never copied from the implementation's constants): the two
differently-shaped transcriptions are this Release's defense against
plausible-but-wrong timing data.
