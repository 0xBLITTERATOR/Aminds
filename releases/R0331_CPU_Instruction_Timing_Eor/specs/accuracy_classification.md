# R0331 — Accuracy Classification

**Classification: Cycle-Accurate (Manifest Sec 17.6), all 24 forms
`EXACT` — no convention, no maximum, no divergence.**

- The three `EOR Dn,Dn` cells (B/W/L) are complete, standalone
  transcriptions of Table 8-4's own `***`-marked cells — not a
  composition, and confirmed not to need one by direct inspection of
  `handle_eor_b_dn_dn`/`handle_eor_l_dn_dn`'s own zero-memory-access
  bodies.
- The 21 remaining forms are `Table 8-4 op Dn,<M> base + Table 8-1 EA`
  compositions, the same mechanism every prior batch used.
- Every form's actual bus-cycle count was measured **exhaustively**
  (all 24 forms, not a sample) — no divergence found for any EOR form,
  including the self-referential `Dn,Dn` case at every size, which
  directly confirms the `***`-cell interpretation against real bus
  behaviour rather than leaving it as an argument from the footnote's
  text alone.
- **Not modelled, by scope (unchanged from ADR-0014):** nothing is
  charged; the machine's observable timeline is unaffected.
- No transcription cell used by this batch is flagged or quarantined.
