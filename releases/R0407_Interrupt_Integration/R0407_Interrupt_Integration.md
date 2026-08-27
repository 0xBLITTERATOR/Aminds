# R0407 — Interrupt Integration

**Status:** FROZEN — **Date:** 2026-08-26/27 —
**New ADR:** ADR-0023 (the interrupt backbone), revision 2.

First of ADR-0022 D7's two successor releases: INTREQ/INTENA, the
PORTS/EXTER wiring, and the IPL derivation replacing R0353's
test-driven interface state. Single release (architecture +
implementation); Gate 3 on Opus per rule 13.

## Gate history

- **Gate 0 (2026-08-26):** research fetched before design — AHRM
  ch. 7 to its leaves, RKM ch. 26, cia.resource. Escalation: new
  architecture (the backbone; a second timed-path resolution level;
  R0353 supersession) → independent Gate 2 before freeze (R0398).
- **Gate 1 (2026-08-26):** design + ADR-0023 revision 1 (Proposed).
- **Gate 2, first attempt (2026-08-27): FAIL.** Four blockers,
  eleven conditions. The reviewer *executed* the proposed migration
  (31 broken checks: the boundary poll reads the level before the
  step's first tick — composition moved to the read point, measured
  at 1 surviving assertion); found RKM node030C — in a subtree the
  research record wrongly called complete — contradicting CC-6's
  silence premise (re-decided: EDGE, interpretation I-4); found the
  RESET instruction's effect on Paula's registers undecided (now
  ADR-0023 D6); and found `max` composition unnumbered and
  starvation-prone (now CC-9, bitwise OR, consequence disclosed).
  All fifteen conditions applied as revision 2. Report archived:
  `docs/gate2_review_attempt1.md`.
- **Gate 2, re-attempt (2026-08-27): PASS WITH CONDITIONS.** All
  four blockers verified genuinely discharged — F-1 measurably: the
  reviewer independently implemented revision 2's exact shape and
  measured the migration at **1 surviving assertion** (the named
  field-read) against rev 1's 31. Ten conditions, none blocking,
  none decision-changing — the largest: D5's node030C argument
  restated accurately (the loss is real on the two multi-driver
  bits under EITHER latch model; I-4 rests on F-II4's transition
  wording), and CC-9's real consequence disclosed (bitwise OR makes
  level 7 synthesisable from two sub-7 maskable drivers — measured;
  "level 7 drivable only via the connector" retracted). Plus: the
  three-clause resolution invariant completed; D6's entry point
  named (`am_chipset_reset`); `am_bus_reset` clears `external_ipl`;
  I-3 reframed as interpretation over a partial statement; five
  equality helpers (not four), bus compared field-by-field; H-7 and
  H-M7 state rows corrected. All applied same day; both reports
  archived in `docs/`. ADR-0023 status: **Accepted subject to
  ratification** (ADR-0021 precedent). The re-attempt reviewer also
  flagged the residual process habit — writing "the sources do not
  state X" before checking what they state adjacent to X — carried
  to Francesco with this release's report.
- **Gate 3 (2026-08-27, Opus via `gate-new-mechanism-implementation`,
  rule 13):** green — `verify` 25,728 → **25,859 / 0** (+131, the new
  `test_machine_interrupts.c`), the R0353 migration landed (15 sites
  + 1 reworded + 1 vacuous check given a real subject), five equality
  helpers extended, the reset_line clause consolidated to one
  `am_chipset_reset`. Rule-14 items in `host/validation_report.md`
  §5.
- **Gate 4 (2026-08-27):** independent confirmation by the
  orchestrating session — counts reproduced, key sites read, frozen
  files verified untouched.
- **Gate 5:** this freeze. ADR-0023 RATIFIED by Francesco in writing
  2026-08-27, before the freeze.

## Erratum against this release's own research record (§30.9)

Revision 1's record claimed RKM ch. 26 was fetched as a "complete
subtree". False: nodes 0301, 0304, 0305, 030A, 030C were missing;
two were load-bearing (030C against CC-6, 0305 for the bus placement
of `external_ipl`). Fetched and verified at Gate 2; the record now
carries the corrected table and F-II10. **Second occurrence of the
completeness failure mode** (first: R0404's Appendix F, found by
R0405's Gate 2) — named as a process defect, not an accident: the
sweep must extract and diff the link graph, not trust the fetcher's
impression. The milestone state file carries the same notice.
