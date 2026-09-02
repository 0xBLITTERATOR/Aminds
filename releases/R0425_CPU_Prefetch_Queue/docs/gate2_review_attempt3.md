# Gate 2 — Architecture Review (attempt 3, focused re-verification) — R0425 / ADR-0035

**Reviewer:** Opus 4.8 (`gate-architecture-review`), blind/independent.
**Date:** 2026-09-02. **Verdict: FAIL — narrow (documentary
blast-radius).** Thesis endorsed a THIRD time; C2/C3/C4/C5 genuinely
resolved (C2 hard-verified against the primary source: "IRC"/"IRD"
occur zero times in the manual, so the re-attribution to the secondary
source is required by the evidence, not merely consistent). §6.4,
§7.3, §14.3/§15.6 all hold; no remediation-introduced overclaim; no
cell pre-declared EXACT.

**The one remaining blocker (C1, third recurrence):** the repo-wide
sweep still had not reached two live documents that affirmed the false
"X-P12/DS-3 discharges with DS-1, owned by the prefetch release":
`PROMPT_CAMPAIGN_LEDGER.md:245` and `docs/roadmap_v1_4_covering_note.md:135`
(the latter missed because it wrote "prefetch-**class**", hyphenated,
which the earlier grep pattern skipped). The reviewer flagged this as
the third consecutive incomplete-sweep and asked for an explicit
clean-sweep RECEIPT, not another "done" assertion.

## Resolved 2026-09-02 (this remediation)

- Both live hits corrected (`PROMPT_CAMPAIGN_LEDGER.md:244-246`,
  `docs/roadmap_v1_4_covering_note.md:134-141`): X-P12/DS-3 is
  non-prefetch (R0347 §5), does NOT discharge with DS-1, not owned by
  R0425.
- **Clean-sweep receipt** added to `research_gate0.md` (the actual
  `grep` commands over all lexical variants + every hit dispositioned).
  Result: zero remaining live false-premise claims. The residual hits
  are all FROZEN history — `R0348:67` (X-P12 grouped as a prefetch
  entry; imprecise, no discharge claim, frozen §11.2), the `R0410`
  Gate-review artifact, and `MACHINE_TIMING_MILESTONE_STATE.md:1584-86`
  (already correct for its date) — dispositioned as frozen-not-edited.

## Endorsed (third time) — the architecture

Two-word queue; level-1 tail placement; reset fill; control-flow/
SR-change flush-refill; PARTIAL X-P6 (3/7) and X-P16 (4/3) with honest
residuals; Visual68000 cycle-exact residual; the C2 secondary-source
posture. "The remaining blocker is repository hygiene adjacent to the
ADR, not the ADR's design." Final approval is Francesco's.
