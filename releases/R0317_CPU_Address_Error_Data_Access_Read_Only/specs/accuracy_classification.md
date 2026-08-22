# R0317 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate, with an
explicitly disclosed scope boundary** (Manifest Sec 4.2).

- The Group-0 exception frame pushed by a data-access trap is produced
  by R0310's own `am_cpu_raise_address_error`, reused verbatim via
  R0311's own wrapper functions - every accuracy classification point
  already established for R0310-R0316 applies unchanged.
- **Scoped to exactly 90 handlers** (CMP/MOVEA/ADDA/SUBA/CMPA's own
  entire memory-form family, all read-only). Roughly 234 word/long
  data-access call sites remain unchecked after this Release - a
  disclosed, tracked, in-progress rollout campaign.
- No bus-cycle timing is modeled for the trap itself (unchanged
  posture, every prior Release).
