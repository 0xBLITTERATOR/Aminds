# R0407 docs

**NEW ADR: ADR-0023** — *The interrupt backbone: INTENA/INTREQ and the
derived IPL* (`docs/adr/0023-interrupt-backbone.md`), the architecture
this release both designs and implements as a single release. Its Gate 2
took **two attempts**, and both reports are archived here:
`gate2_review_attempt1.md` returned **FAIL** on four blockers — the
reviewer *executed* revision 1's proposed `external_ipl` migration and
measured it at 31 broken assertions, found RKM node030C (in a subtree
the research record wrongly called complete) contradicting CC-6's
"genuine silence" premise, found the RESET instruction's effect on
Paula's registers undecided, and found `max` composition unnumbered and
starvation-prone; `gate2_review_attempt2.md` returned **PASS WITH
CONDITIONS** on revision 2, verifying all four blockers discharged —
F-1 measurably, by independently implementing revision 2's exact shape
and measuring the migration at 1 surviving assertion. All twenty-five
conditions across the two passes were applied, ADR-0023 was ratified by
Francesco in writing on 2026-08-27 (with I-4's open edge/level question
and CC-9's NMI-synthesis consequence explained at hand-over — both keep
their discharge triggers), and the frozen design
`interrupt_backbone_design.md` and the research record
`research_interrupt_integration.md` sit beside them, the latter
carrying the §30.9 erratum for its own false "complete subtree" claim.
**Gate 3 ran on Opus** via `gate-new-mechanism-implementation`, rule
13's escalation, decided at Gate 0 and expressly re-confirmed by the
Gate 2 re-attempt's own record; its evidence is in
`../host/validation_report.md` and the suite-to-section map in
`../tests/README.md`. The Bare-Metal Target Validation this release will
eventually need is *named* in that report's §6 and deliberately not
performed — that step is Francesco's alone.
