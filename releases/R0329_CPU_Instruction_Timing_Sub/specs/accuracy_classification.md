# R0329 — Accuracy Classification

**Classification: Cycle-Accurate composition (Manifest Sec 17.6), all
78 forms `EXACT` — no convention, no maximum, no divergence.**

- Every published cell is `Table 8-4 SUB base + Table 8-1 EA`. Table
  8-4's SUB row was confirmed byte-for-byte identical to its ADD/ADDA
  row by direct comparison of both rows' own printed text (not assumed
  from the mnemonics' shared shape) — see
  `specs/instruction_timing_sub_semantics.md` Sec 3.
- The `**` Long-size bump is applied per R0328's own resolved reading,
  reused unchanged (that reading's own three-way verification stands
  from R0328; only the mnemonic here is new, not the rule).
- Every form's actual bus-cycle count (measured for a representative
  26-form sample, including both `**`-trigger cases at every size)
  equals its published `r`/`w` exactly — no divergence found for any
  SUB/SUBA form, the same finding established for MOVE/MOVEA and
  ADD/ADDA.
- **Not modelled, by scope (unchanged from ADR-0014):** nothing is
  charged; the machine's observable timeline is unaffected.
- No transcription cell used by this batch is flagged or quarantined.
