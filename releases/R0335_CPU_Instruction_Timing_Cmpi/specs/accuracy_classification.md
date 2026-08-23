# R0335 — Accuracy Classification

**Classification: Cycle-Accurate (Manifest Sec 17.6), all 24 forms
`EXACT` — no convention, no maximum, no divergence.**

- The 3 `CMPI #,Dn` cells (B/W/L) are complete, standalone
  transcriptions of Table 8-5's own un-marked `op #,Dn` cells — not a
  composition, confirmed against `handle_cmpi_b_dn`'s own
  single-bus-access body. The Long value (`14(3/0)`) was re-confirmed
  against the primary source text directly for CMPI's own row, not
  assumed from ANDI's own coincidentally-identical value at R0334.
- The 21 remaining forms are `Table 8-5 op #,M base + Table 8-1 EA`
  compositions, all read-only (`w=0` throughout) — confirmed against
  `handle_cmpi_b_ai`'s own body (a real read, no corresponding write
  anywhere in the handler), the same shape CMP itself had at Table 8-4.
- Every addressing mode was measured directly against real bus
  behaviour at least once (9 of the 24 forms) — no divergence found
  for any form measured, `w=0` confirmed throughout.
- **Not modelled, by scope (unchanged from ADR-0014):** nothing is
  charged; the machine's observable timeline is unaffected.
- No transcription cell used by this batch is flagged or quarantined.
- **Explicitly out of scope, not a gap in this batch's own claimed
  surface:** MOVEQ, ADDQ, SUBQ — the remaining Table 8-5 mnemonics,
  later B7-family slices.
