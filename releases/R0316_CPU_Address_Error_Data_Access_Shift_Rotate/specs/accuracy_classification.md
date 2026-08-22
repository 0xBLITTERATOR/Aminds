# R0316 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate, with an
explicitly disclosed scope boundary** (Manifest Sec 4.2).

- The Group-0 exception frame pushed by a data-access trap is produced
  by R0310's own `am_cpu_raise_address_error`, reused verbatim via
  R0311's own wrapper functions - every accuracy classification point
  already established for R0310-R0315 applies unchanged.
- **Scoped to exactly 56 handlers** (the eight shift/rotate mnemonics'
  own entire Memory `<ea>` form, word-only - matching real hardware's
  own constraint precisely, not merely as an implementation
  convenience). Roughly 324 word/long data-access call sites remain
  unchecked after this Release - a disclosed, tracked, in-progress
  rollout campaign.
- No bus-cycle timing is modeled for the trap itself (unchanged
  posture, every prior Release).
