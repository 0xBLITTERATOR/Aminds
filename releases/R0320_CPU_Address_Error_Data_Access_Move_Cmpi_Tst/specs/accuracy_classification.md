# R0320 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate, with an
explicitly disclosed scope boundary** (Manifest Sec 4.2).

- The Group-0 exception frame pushed by a data-access trap is produced
  by R0310's own `am_cpu_raise_address_error`, reused verbatim via
  R0311's own wrapper functions - every accuracy classification point
  already established for R0310-R0319 applies unchanged.
- **MOVE's own data-access alignment coverage is now 100% complete**
  across every addressing mode (plain AI - R0311; all remaining forms
  - R0320). CMPI's and TST's own entire memory-form family are also
  now complete.
- **Auto-modify side effects correctly do not commit on a trap**,
  matching real MC68000 hardware precisely - a faulting Postincrement/
  Predecrement access leaves the address register exactly where it
  was before the instruction began, confirmed by dedicated test.
- Roughly 49 word/long data-access call sites remain unchecked after
  this Release - a disclosed, tracked, in-progress rollout campaign.
- Byte-sized forms correctly have no alignment constraint, matching
  real hardware.
- No bus-cycle timing is modeled for the trap itself (unchanged
  posture, every prior Release).
