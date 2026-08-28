# R0412 — Sprite DMA

**Status:** FROZEN — **Date:** 2026-08-28 — **New ADR:**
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
- **Gate 3 (2026-08-28, Opus via `gate-new-mechanism-implementation`,
  rule 13):** implemented per spec S-1..S-6, no unimplementable
  lines, no stops. 56 scalars with explicit reset lines; 48 selects
  in the one table; the engine's slot map is ONE derived spelling
  asserted against the frozen grid in sixteen named checks;
  `test_sprite_dma.c` nine groups, 180 checks — including the
  manual's own 13-pair reuse listing, the full cumulative steal
  table with the half-theft shear and the N-1 window corner, and
  the node02D2 cross-engine demonstration. **The agnus_skeleton
  sweep's outcome:** the two live DMACON sites move four channel
  states each on line 0 — zero fetches, zero registers (CC-21
  clause 2 suppresses line-0 fetches) — so NO park-style repair was
  needed (§6.5); a churn-shape regression guard was added to group
  9 instead. Two test-authoring bugs found and fixed, recorded in
  place; one real machine property discovered and recorded IN the
  test: frame 0's first chipset tick is CCK 1, so the Copper's VB
  reload at (0,0) never fires in frame 0 — the node02D2
  demonstration runs in the second field, where the 18th MOVE lands
  at hpos $46 exactly.
- **Gate 4 (2026-08-28, independent confirmation by the
  orchestrating session):** `verify` re-run: **26,605 PASS / 0
  FAIL** (26,425 + 180); `check_bus_discipline.sh` exit 0; git
  diff EMPTY on `am_bus.c`, `am_memory.c`, `test_copper.c`,
  `test_bitplane_dma.c`, `test_agnus_skeleton.c` — the no-arbiter,
  no-router, no-casualty claims verified as diffs, not prose.
  **The one interpretive choice adjudicated and ACCEPTED:** CC-21
  clause (1) runs UNGATED by DMACON — verified against the
  Copper's own precedent (`am_chipset.c:1833`: the VB reload sits
  BEFORE the DMACON gate), consistent with S-3's unqualified "all
  channels"; observable, and asserted by group 8. The slot-B
  re-evaluation of `vpos == VSTOP` (no eighth field added) accepted
  on ADR D1's fixed field list; the single-even-clock SPRxCTL-write
  divergence is documented at `spr_tick`. The stale §16.2 figure
  corrected (2419 measured).
- **Gate 5 (2026-08-28): FROZEN.** ADR-0028 awaits Francesco's
  ratification.
