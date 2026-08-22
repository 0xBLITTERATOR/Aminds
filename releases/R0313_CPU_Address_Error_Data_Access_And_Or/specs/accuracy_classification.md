# R0313 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate, with an
explicitly disclosed scope boundary** (Manifest Sec 4.2).

- The Group-0 exception frame pushed by a data-access trap is produced
  by R0310's own `am_cpu_raise_address_error`, reused verbatim via
  R0311's own wrapper functions - every accuracy classification point
  already established for R0310/R0311/R0312 applies unchanged.
- **Scoped to exactly 63 handlers** (AND/OR's own entire memory-form
  family, minus the pre-existing `handle_and_w_pcdi_dn` gap - see
  `specs/data_access_alignment_semantics.md`). Roughly 688 word/long
  data-access call sites remain unchecked after this Release - a
  disclosed, tracked, in-progress rollout campaign.
- Byte-sized AND.B/OR.B accesses correctly have no alignment
  constraint, matching real hardware.
- No bus-cycle timing is modeled for the trap itself (unchanged
  posture, every prior Release).
