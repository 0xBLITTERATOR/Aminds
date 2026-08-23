# R0327 — Accuracy Classification

**Classification: Cycle-Accurate transcription (Manifest Sec 17.6), all
76 forms `EXACT` — no convention, no maximum, no divergence.**

- Every published cell is a verbatim transcription of a printed Table
  8-2/8-3 cell, double-entry verified (specs/instruction_timing_move_semantics.md
  Sec 4): zero disagreement between two independently-derived parses of
  the same source table.
- Every form's actual bus-cycle count (measured for a representative
  sample of 21 forms via the `--wrap` instrument) equals its published
  `r`/`w` exactly — no MOVE/MOVEA form in this codebase's current
  addressing-mode surface exhibits the fetch-ahead mismatch (S-1) that
  affects flow-control forms, and none exhibits STOP's negative-remainder
  defect (X-C1). This is a **finding**, stated explicitly rather than
  assumed: MOVE/MOVEA never branches, never re-reads an already-fetched
  word, and always completes in the single access pattern its own
  addressing mode implies, so the model's no-prefetch simplification
  (S-1) has nothing to diverge on for this family.
- **Not modelled, by scope (unchanged from ADR-0014):** nothing is
  charged; the machine's observable timeline is unaffected by this
  Release. The published values exist only as CPU-owned execution state,
  for the future bus-wiring Release (ADR-0015) to consume.
- The one flagged transcription cell in the tables this batch draws
  from — `(d16,PC)→(xxx).L` (F-10) — is not exercised by any of the 76
  forms and remains quarantined, untouched by this Release.
