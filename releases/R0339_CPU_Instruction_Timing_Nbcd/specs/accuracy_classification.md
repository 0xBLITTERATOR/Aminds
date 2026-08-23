# R0339 — Accuracy Classification

**Classification: Cycle-Accurate (Manifest Sec 17.6), all 8 forms
`EXACT` — no convention, no maximum, no divergence.**

- The 1 `Register` cell is a complete, standalone transcription of
  Table 8-6's own printed value — not a composition, confirmed against
  `handle_nbcd`'s own zero-memory-access body.
- The 7 remaining forms are `Table 8-6 Memory base + Table 8-1 EA`
  compositions, confirmed against `handle_nbcd_ai`'s own body: a real
  destination read followed by a real write, the same shape CLR's own
  memory forms had at R0338.
- All 8 forms were measured directly against real bus behaviour,
  exhaustively — no divergence found.
- **Not modelled, by scope (unchanged from ADR-0014):** nothing is
  charged; the machine's observable timeline is unaffected.
- No transcription cell used by this batch is flagged or quarantined.
- **Explicitly out of scope, not a gap in this batch's own claimed
  surface:** Scc, TAS, TST — the remaining Table 8-6 mnemonics, later
  B8-family slices.
