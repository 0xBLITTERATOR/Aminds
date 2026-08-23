# R0341 — Accuracy Classification

**Classification: Cycle-Accurate (Manifest Sec 17.6), all 16 rows
`EXACT` — no convention, no maximum, no divergence, no exception-list
entry.**

- Both outcome constants (`4(1/0)` False, `6(1/0)` True) are complete,
  standalone transcriptions of Table 8-6's own printed values — not
  compositions, confirmed against `resolve_scc`'s own zero-memory-
  access body.
- Every one of the 30 reachable forms (16 conditions × 2 outcomes,
  less ST/SF's own unreachable third case) was measured directly
  against real bus behaviour, exhaustively — real access matches the
  documented, published cell exactly at every form, for both
  outcomes. Unlike R0340's own TAS finding, there is no shortfall to
  disclose here: the mechanism is a clean selection between two
  correct values, not a divergence between one documented value and
  real behaviour.
- **Not modelled, by scope (unchanged from ADR-0014):** nothing is
  charged; the machine's observable timeline is unaffected.
- No transcription cell used by this batch is flagged or quarantined.
- **Explicitly out of scope, disclosed as a genuine gap, not a
  timing question:** Scc's own Memory-column forms (7 addressing modes
  × 16 conditions) — no dispatch row exists for any of them in this
  codebase; a pre-existing CPU-implementation gap (Smallest Correct
  Change, Manifest Sec 6.5). TST — the last remaining Table 8-6
  mnemonic, a later B8-family slice.
