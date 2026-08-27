# R0409 — Agnus Skeleton: Beam, DMACON, VERTB

**Status:** FROZEN — **Date:** 2026-08-28 — **New ADR:**
ADR-0025 (the Agnus skeleton).

First release of the Agnus component (milestone order: after the CIA
phase closed at R0408). Single release; Gate 3 on Opus per rule 13
(new chipset state, a new memory attach).

## 1. Why it exists

The milestone reaches Agnus with none of Agnus's DMA clients in
existence. The honest first claim is the skeleton: the beam made
readable (VPOSR/VHPOSR from the master clock's own counters), the
DMA control register with its documented SET/CLR protocol (gating
nothing yet, and saying so), and VERTB — the first custom-chip
hardware interrupt source — wired into the R0407 backbone at the
frame wrap. The arbiter is confirmed rather than modified: the fixed
channels' slots are the odd slots the R0356 parity rule already
withholds from the CPU (research record F-AG3), and R0395's class
grid stays checked data until its requesters arrive.

## 2. Gate history

- **Gate 0 (2026-08-28):** research record F-AG1…F-AG9 from the
  complete AHRM cache (745 nodes, closure verified — the three
  completeness correctives structurally satisfied).
- **Gate 1 (2026-08-28):** ADR-0025 + design; the record's five
  scope questions decided (D1-D6; two interpretations I-6/I-7, one
  named deferral).
- **Gate 2, first attempt (2026-08-28): FAIL.** "The decisions are
  right and the reasons are invented" — the reviewer's own summary,
  earned: six on-topic cached nodes unread (F-AG10…F-AG15 now in the
  record — **the completeness family's FOURTH occurrence — R0404 Appendix F,
  R0407 RKM ch. 26, R0408 the scanned Appendix B, now R0409 — and
  the first by reading selection** (the attempt-1 reviewer's own
  count said third, skipping R0408; corrected here): node018A's beam bit table lives in ch. 8
  because of the light pen, and a chapter-level exclusion swallowed
  a register-level source); I-6's LOF justification was an invention
  and its value REVERSED (LOF = 0: "0=short frame" + the 312-line
  frame is the short field); H-1 disposed (lengths sourced, phase
  still conventional, the suite derives rather than asserts); I-8
  numbers the bits-14-1 source conflict; H-M7 named as every beam
  value's substrate with the rider restated; CC-13 numbers DMACON's
  reset; three false Consequences corrected (four enumerated
  casualty sites; the wiring obligation stated by predicate — seven
  helper files, not five). All ten conditions applied as revision 2.
- **Gate 2, re-attempt (2026-08-28): FAIL.** One blocker, the
  sharpest of the milestone: **the register-sweep corrective rev 2
  itself authored was written and not executed** — running it found
  node00A2 (VPOSR's chip-ID field documented per profile: PAL $00,
  NTSC $10), node0123/0126 (sourcing I-7), node02CD (second LOF
  polarity corroboration). **Second erratum against this release's
  own Gate 0**: the fourth corrective's first application was
  ceremonial; F-AG16…F-AG20 record the executed sweep. Eleven
  further conditions (all documentary), applied as revision 3: I-8
  re-derived per profile with the deferral retired; I-6's
  interpretive step named with strengtheners; H-1 provenance
  corrected (re-confirms, not sources); component-order settled
  (bitplane DMA = Agnus's successor); couplings and
  pointer-identity assertions stated. Both reports archived in
  `docs/`.
- **Gate 2, third attempt (2026-08-28): PASS WITH CONDITIONS.** The
  attempt-2 blocker verified genuinely discharged — the reviewer
  independently reproduced the sweep's counts (VPOSR 12, VHPOSR 9,
  DMACON 25), verified all five additions verbatim, and triaged the
  remainder itself: **nothing left in the cache falsifies a decided
  value**. Ten documentary conditions (the sharpest: the ADR's own
  composition formula still omitted the chip-ID term its prose
  decided — the churn pattern "prose gets rewritten, tables and
  headers do not", named as such), all applied and **verified by
  diff** per the review's condition 10. The state file gains the
  milestone's meta-corrective: *a corrective is not applied until it
  is executed and its execution is shown*. All three reports
  archived in `docs/`. ADR-0025: Accepted subject to ratification.
- **Gate 3 (2026-08-28, Opus, rule 13):** green — verify 26,040 →
  **26,151 / 0** (+111, the new `test_agnus_skeleton.c`); the
  casualty sweep re-run against this implementation BEFORE any test
  text was edited (all numeric assertions proven to survive); five
  mutation checks; three test-authoring bugs found and fixed (one an
  unspecified-evaluation-order hazard). Eight rule-14 items in the
  validation report — item 5 names the one place the implementation
  is stricter than the suite can prove.
- **Gate 4 (2026-08-28):** independent confirmation by the
  orchestrating session; key sites read; all items accepted.
- **Gate 5:** this freeze. ADR-0025: Accepted subject to
  ratification — Francesco's, with the delta explained at
  hand-over.

## 3. Deliverables

ADR-0025; `docs/agnus_skeleton_design.md`;
`docs/research_agnus_ground_truth.md`; spec at Gate 2 verdict;
`specs/`, `tests/`, `host/`, `target/` per the standard structure.
