# Release R0356
## Memory System — The Bus Access Class

**Release ID:** R0356 · **Status:** FROZEN (Gate 5, 2026-08-24)
(ADR-0016 Decision 3, second of the three-release split; Accepted
subject to ratification)
**Milestone:** Memory System · **Manifest** 1.3 · **Roadmap** 1.3
**Gate 3 model:** the recorded Opus recommendation WAS retried —
three invocations of `gate-new-mechanism-implementation`, three
consecutive 529 Overloaded terminations (the third died mid-read after
46 tool calls; the tree was verified untouched after each). Confirmed
unavailable for the window; executed as main-session implementation on
claude-fable-5 (effort max) — the recorded fallback, noted per rule 14.

# 1. One concept

`am_bus_cpu_cycle` learns which accesses arbitrate: chip RAM and the
custom-register window contend for the even slot (H-3) as R0352 built
it; ROM, the CIA pages, the placeholder devices and unmapped space are
UNCONDITIONED — no slot-eligibility wait, an immediate 2-CCK grant that
STILL counts in `cpu_word_cycles` (U5/C4), because the boundary charge
`published_n/2 − 2·cpu_word_cycles` counts granted word cycles, not
arbitrated ones — a class that did not count would double the cost of
every ROM-resident instruction.

# 2. What this closes

R0355's disclosed interim (every window ARBITRATED) ends. The two
odd-slot parity assertions in test_memory_map.c that R0355 named as
scheduled expiries are updated by this Release (3 CCK → 2 CCK), with
the citation trail R0326's quarantine discipline established.

# 3. Gate trail — executed

Gate 0/1: this document + specs/ (the enumeration was trivial and
exact: one production caller, two test callers). Gate 2: ADR-0016's
two-pass review (this release implements reviewed Decision 3).
Gate 3: main session under the recorded fallback (header note).
Gate 4: full `verify` PASS — 118/118 suites, zero warnings; the
changed set is byte-for-byte the spec's expected-non-empty list, and
every protected file is zero-diff. Both touched suites passed on
first build. Gate 5: frozen 2026-08-24. Target: N/A.

# 4. What the tests now pin

- The four-way class matrix at an ODD slot: ROM 2 CCK and CIA 2 CCK
  (UNCONDITIONED — R0355's two scheduled expiries, honoured with their
  trail kept), chip 3 CCK and custom registers 3 CCK (ARBITRATED — the
  H-M7 inference now has an observable to expire against, per C8).
- U5's machine-level observable: one am_machine_step of a NOP fetched
  FROM ROM costs exactly 2 CCK (fetch grant 2 + boundary remainder
  4/2 − 2·1 = 0). A class that did not count granted word cycles would
  make that 4 — every ROM-resident instruction double-charged.
- An UNCONDITIONED grant increments cpu_word_cycles (U5, direct), and
  an UNCONDITIONED cycle can END on an odd slot — nothing re-phases it.
- `(am_bus_access_class_t)7` is rejected exactly as `(am_bus_width_t)7`
  is (C7), before any machine time moves.
