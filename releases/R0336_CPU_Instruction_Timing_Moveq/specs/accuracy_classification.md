# R0336 — Accuracy Classification

**Classification: Cycle-Accurate (Manifest Sec 17.6), the 1 form
`EXACT` — no convention, no maximum, no divergence.**

- MOVEQ's own single cell (`4(1/0)`) is a complete, standalone
  transcription of Table 8-5's own printed value — not a composition,
  confirmed against `handle_moveq`'s own zero-memory-access body.
- Measured directly against real bus behaviour (1 of 1 forms) — no
  divergence found. Three separate exposure-suite forms (different
  register, different immediate values) all confirm the same published
  cell, ruling out any accidental register- or value-dependence.
- **Not modelled, by scope (unchanged from ADR-0014):** nothing is
  charged; the machine's observable timeline is unaffected.
- No transcription cell used by this batch is flagged or quarantined.
- **Explicitly out of scope, not a gap in this batch's own claimed
  surface:** ADDQ, SUBQ — the remaining Table 8-5 mnemonics, a later
  B7-family slice.
