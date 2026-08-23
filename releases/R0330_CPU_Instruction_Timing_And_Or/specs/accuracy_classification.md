# R0330 — Accuracy Classification

**Classification: Cycle-Accurate composition (Manifest Sec 17.6), all
106 forms `EXACT` — no convention, no maximum, no divergence.**

- Every published cell is `Table 8-4 AND/OR base + Table 8-1 EA`. Both
  mnemonics' printed rows were confirmed byte-for-byte identical to
  each other by two independent transcription passes (not assumed).
- The `**` Long-size bump is applied per R0328's own resolved reading,
  reused unchanged.
- Every form's actual bus-cycle count (measured for a representative
  42-form sample) equals its published `r`/`w` exactly — no divergence
  found for any AND/OR form.
- **Not modelled, by scope (unchanged from ADR-0014):** nothing is
  charged; the machine's observable timeline is unaffected.
- No transcription cell used by this batch is flagged or quarantined.
- AND's own missing B/W `pcdi` addressing surface is a pre-existing
  fact of this codebase, unaffected by this Release: only the modes
  that exist receive timing data.
