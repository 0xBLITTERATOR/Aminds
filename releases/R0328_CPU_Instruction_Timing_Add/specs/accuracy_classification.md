# R0328 — Accuracy Classification

**Classification: Cycle-Accurate composition (Manifest Sec 17.6), all
77 forms `EXACT` — no convention, no maximum, no divergence.**

- Every published cell is `Table 8-4 base + Table 8-1 EA`, per Section
  8's own "+" rule, verified three independent ways (see
  `specs/instruction_timing_add_semantics.md` Sec 5): two independent
  transcriptions of the source tables, and direct inspection of the
  actual handler access pattern for the two cases the Long-size `**`
  bump rule bears on.
- The `**` bump (register-direct/immediate EA at Long size increases
  the base from 6 to 8 clocks, with Table 8-1's own EA time still
  added on top) is applied per the footnote's own text, confirmed
  against real handler behaviour rather than assumed.
- Every form's actual bus-cycle count (measured for a representative
  sample of 26 forms via the `--wrap` instrument, including both
  `**`-trigger cases at all three sizes) equals its published `r`/`w`
  exactly — no divergence found for any ADD/ADDA form. Stated
  explicitly as a finding: ADD/ADDA has no prefetch-sensitive branching
  and no STOP-like negative-remainder defect, the same class of finding
  B1 (MOVE/MOVEA) established for its own family.
- **Not modelled, by scope (unchanged from ADR-0014):** nothing is
  charged; the machine's observable timeline is unaffected. The
  published values exist only as CPU-owned execution state, for the
  future bus-wiring Release (ADR-0015) to consume.
- No transcription cell used by this batch is flagged or quarantined —
  the four flagged cells (three from R0325's F-10, plus Table 8-12's
  RTR) all lie outside Table 8-4's ADD/ADDA row and Table 8-1.
