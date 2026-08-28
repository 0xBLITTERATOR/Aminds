# R0412 — Sprite DMA

**Status:** OPEN, at Gate 2 — **Date:** 2026-08-28 — **New ADR:**
ADR-0028 (Proposed) — **Model:** session default (no pin); Gate 2
via `gate-architecture-review`; Gate 3 escalation per rule 13.

## Scope

The eight sprite DMA channels on the fixed grid's odd $18-$37 slots:
state machine (node00C8), 48 registers into R0411's one decode
table, arm/disarm write semantics, bitplane precedence (F-BP12),
SRC-1 discharged by derivation. Agnus side only — Denise semantics
deferred, named (F-SP11).

## Gate history

- **Gate 0 (2026-08-28):** research record — the first under
  `GATE0_RESEARCH_PROTOCOL.md`: sweep shown (110 nodes), full
  disposition table, F-SP1…F-SP13, SRC-1 dissolved by
  BPU-parameterized derivation, I-9 numbered.
- **Gate 1 (2026-08-28):** ADR-0028 + design (state table, slot
  map, engine, eight suite groups).
- **Gate 2, first attempt (2026-08-28): FAIL** — three blockers,
  all specification, verified by the reviewer's own execution: F-1
  the slot closed form placed sprites 4-7 outside the frozen
  region; F-2 the state machine's transitions inconsistent in
  three reachable cases (zero-height; the manual's null-sprite
  idiom streaming data all field; a persistently denied slot B
  never terminating); F-3 the field restart cited as sourced when
  inferred — and at (0,0) it breaks node02D2's own listing (five
  of eight channels fetch stale pointers). Fifteen conditions
  C-1..C-15, five of them Gate 0 record repairs under the new
  protocol's own checklists — the protocol's first live catch.
  Report archived verbatim (`docs/gate2_review_attempt1.md`).
- **Gate 1 rework (2026-08-28), rev 2:** the machine is BEAM-DRIVEN
  (CC-20 rev 2 — transitions bind to slot positions, node00C8's
  comparisons are beam comparisons); CC-21 numbers the restart at
  the vpos 0→1 boundary with node02D2 demonstrated under it and
  (0,0) recorded as the rejected rival; the slot formula is
  $19+4n/$1B+4n, one spelling, suite-asserted against the frozen
  grid; the full steal table published; SRC-1 closes, I-9 inherits
  its residual; SRC-3 recorded (CTL bit 3); F-SP14 shows the
  reset-value search; the agnus_skeleton casualty named in
  advance.
- **Gate 2, re-attempt (2026-08-28): PASS WITH CONDITIONS.** All
  three blockers verified repaired by execution (slot map against
  the frozen function; the three state-machine walks — zero-height
  same-line, null sprite quiet all field, denied-B terminates; the
  CC-21 demonstration re-derived, 18th MOVE at hpos $46; the steal
  table rebuilt from the live engine, 12/12 rows). Eleven
  conditions C-16…C-26, applied: CC-21 stated as TWO clauses (the
  "equivalently" was false for a channel ACTIVE across the wrap);
  gate-off = channel frozen entirely, distinct from denial; the
  half-theft precision (always leaves ACTIVE; the sheared control
  pair bounded by CC-21) with the flagship $37-only suite row;
  48/62 counts; F-SP14 in the ground-truth line; the bench DMACON
  site restored as unable to arm; hpos $46 exact; the sweep
  patterns stated; CC-19's trigger and owner; the 8-per-line cost;
  node0088 as shape-corroboration, not a vote. Report archived
  (`docs/gate2_review_attempt2.md`). ADR-0028 at revision 3.
- **Independent blind second review (2026-08-28): CONCUR WITH
  NOTES.** Run blind (no access to the Gate 2 reports); every
  check re-executed from sources and frozen code — six
  state-machine walks including the manual's 13-pair reuse
  structure reproduced word-for-word, the steal table 12/12, the
  CC-21 demonstration and its five-of-eight rival table re-derived
  independently. Eleven notes N-1…N-11 applied (the two catches:
  CC-20's invariant conditional on the vertical gate, with the
  DIWSTRT-0 corner now disclosed and suite-rowed; the rival's
  null-sprite clause a rev-1 fossil, corrected). Report archived
  (`docs/independent_adr0028_review.md`). ADR-0028: **Accepted
  subject to ratification**.
- **Gate 3 (Opus, rule 13):** next.
