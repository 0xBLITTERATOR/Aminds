# R0348 — Accuracy Classification

**Classification: Cycle-Accurate (Manifest Sec 17.6), all 19 rows
`EXACT`. Nothing disclosed, nothing quarantined, nothing conventional.**

- All 19 constants are complete, standalone transcriptions of Table
  8-11's printed cells. Nothing is composed with Table 8-1.
- **All 19 forms match their documented `r`/`w` exactly** against the
  real bus, measured before any constant was written. This is the
  first table since Table 8-5 (R0333–R0337) with no divergence of any
  kind, and it is recorded as a finding rather than as an absence:
  after S-2, S-3 and six Class P entries, a clean table is evidence
  that those divergences are localised facts about specific
  instructions, not a systematic mismatch between the manual and this
  implementation.
- **Not modelled, by scope (unchanged from ADR-0014):** nothing is
  charged; the machine's observable timeline is unaffected.
- **Table 8-11 is now closed.**
- One quarantined cell remains open campaign-wide: Table 8-12's RTR,
  which R0326 Sec 8.3 judges semantically impossible (printed 20(2/0),
  proposed 20(5/0)). It belongs to Table 8-12's batch and will be X-C5.
