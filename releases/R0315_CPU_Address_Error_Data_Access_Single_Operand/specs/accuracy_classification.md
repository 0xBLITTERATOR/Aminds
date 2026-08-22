# R0315 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate, with an
explicitly disclosed scope boundary** (Manifest Sec 4.2).

- The Group-0 exception frame pushed by a data-access trap is produced
  by R0310's own `am_cpu_raise_address_error`, reused verbatim via
  R0311's own wrapper functions - every accuracy classification point
  already established for R0310-R0314 applies unchanged.
- **CLR's own discarded-read now correctly participates in alignment
  checking**, matching real hardware precisely: the read cycle CLR
  performs before its write (needed for bus-accuracy even though the
  read's own VALUE is discarded) is exactly as fault-prone as any
  other read, and the wrapper conversion now (after this Release's own
  script fix) correctly subjects it to the same check.
- **Scoped to exactly 56 handlers** (CLR/NOT/NEG/NEGX's own entire
  memory-form family). Roughly 436 word/long data-access call sites
  remain unchecked after this Release - a disclosed, tracked,
  in-progress rollout campaign.
- Byte-sized `.B` accesses correctly have no alignment constraint,
  matching real hardware.
- No bus-cycle timing is modeled for the trap itself (unchanged
  posture, every prior Release).
