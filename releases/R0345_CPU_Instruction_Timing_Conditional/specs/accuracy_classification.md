# R0345 — Accuracy Classification

**Classification: Cycle-Accurate (Manifest Sec 17.6), all 18 rows
`EXACT` — no convention, no maximum. Three forms carry new Class P
exception-list entries.**

- All five constants are complete, standalone transcriptions of Table
  8-9's printed cells. Nothing is composed with Table 8-1: branch
  instructions have no effective-address operand.
- **DBcc's three cells are selected on real evaluated CPU state** —
  the condition, then the decremented counter — with `kind` staying
  `EXACT` throughout. This is R0341's Scc mechanism extended from two
  constants to three; no new mechanism was required.
- **Three new Class P entries (X-P8, X-P9, X-P10)**: BRA.B, BSR.B and
  DBcc's counter-expired cell each perform one read fewer than their
  documented figure, all three attributable to S-1's fetch-ahead. The
  published values remain the documented ones, per ADR-0014's contract;
  the divergence is disclosed and asserted separately.
- The remaining forms — BRA.W, BSR.W, DBcc cc-true and DBcc
  branch-taken — match their documented `r`/`w` exactly against the
  real bus.
- **Not modelled, by scope (unchanged from ADR-0014):** nothing is
  charged; the machine's observable timeline is unaffected.
- No transcription cell used by this batch is flagged or quarantined.
- **Table 8-9 is now closed** — 18 rows here plus R0326's own 14 Bcc.
