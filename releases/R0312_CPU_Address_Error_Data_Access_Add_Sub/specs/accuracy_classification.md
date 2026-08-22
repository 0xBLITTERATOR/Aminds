# R0312 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate, with an
explicitly disclosed scope boundary** (Manifest Sec 4.2).

- The Group-0 exception frame pushed by a data-access trap is produced
  by R0310's own `am_cpu_raise_address_error`, reused verbatim via
  R0311's own wrapper functions, also reused verbatim - every
  accuracy classification point already established for R0310/R0311
  applies unchanged.
- **Scoped to exactly 64 handlers** (ADD/SUB's own entire memory-form
  family). Every OTHER word/long data-access call site in the codebase
  (roughly 1068 after this Release) remains unchecked - a disclosed,
  tracked, in-progress rollout campaign, not a silent scope gap.
- **The DI/PCDI extension-word-vs-computed-address distinction is
  correctly modeled**: real MC68000 hardware's own bus interface unit
  would likewise only fault on the actual data-access cycle, not on
  reading the displacement value itself (a legitimate, always-aligned
  fetch-stream read) - this Release's own behavior matches that
  distinction precisely, confirmed by dedicated tests.
- Byte-sized ADD.B/SUB.B accesses correctly have no alignment
  constraint, matching real hardware - this Release does not (and
  should not) introduce any check for them.
- No bus-cycle timing is modeled for the trap itself (unchanged
  posture, every prior Release).
