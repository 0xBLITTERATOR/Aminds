# R0333 — Accuracy Classification

**Classification: Cycle-Accurate (Manifest Sec 17.6), all 48 forms
`EXACT` — no convention, no maximum, no divergence.**

- The 6 `ADDI/SUBI #,Dn` cells (B/W/L for each mnemonic) are complete,
  standalone transcriptions of Table 8-5's own un-marked `op #,Dn`
  cells — not a composition, and confirmed not to need one by direct
  inspection of `handle_addi_b_dn`'s own single-bus-access body.
- The 42 remaining forms are `Table 8-5 op #,M base + Table 8-1 EA`
  compositions, structurally the same mechanism every prior batch used
  for its own memory-destination forms.
- Every addressing mode was measured directly against real bus
  behaviour at least once for both ADDI and SUBI (16 of the 48 forms)
  — no divergence found for any form measured.
- **Not modelled, by scope (unchanged from ADR-0014):** nothing is
  charged; the machine's observable timeline is unaffected.
- No transcription cell used by this batch is flagged or quarantined.
- **Explicitly out of scope, not a gap in this batch's own claimed
  surface:** ADDQ, ANDI, CMPI, EORI, MOVEQ, ORI, SUBQ (later B7-family
  slices) and ANDI's own `ANDI to CCR`/`ANDI to SR` forms (Table 8-12,
  a different table entirely).
