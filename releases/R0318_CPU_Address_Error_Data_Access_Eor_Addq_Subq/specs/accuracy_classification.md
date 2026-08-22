# R0318 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate, with an
explicitly disclosed scope boundary** (Manifest Sec 4.2).

- The Group-0 exception frame pushed by a data-access trap is produced
  by R0310's own `am_cpu_raise_address_error`, reused verbatim via
  R0311's own wrapper functions - every accuracy classification point
  already established for R0310-R0317 applies unchanged.
- **Scoped to exactly 42 handlers** (EOR's and ADDQ's/SUBQ's own
  entire memory-form family). Roughly 150 word/long data-access call
  sites remain unchecked after this Release - a disclosed, tracked,
  in-progress rollout campaign.
- ADDQ's/SUBQ's own An-direct destination form correctly has no
  alignment check - it modifies an address register directly, with no
  Memory access at all.
- Byte-sized forms correctly have no alignment constraint, matching
  real hardware.
- No bus-cycle timing is modeled for the trap itself (unchanged
  posture, every prior Release).
