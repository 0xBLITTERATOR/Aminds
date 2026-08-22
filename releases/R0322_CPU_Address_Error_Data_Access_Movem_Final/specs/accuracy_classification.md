# R0322 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate, with an
explicitly disclosed scope boundary** (Manifest Sec 4.2).

- The Group-0 exception frame pushed by a data-access trap is produced
  by R0310's own `am_cpu_raise_address_error`, reused verbatim via
  R0311's own wrapper functions - every accuracy classification point
  already established for R0310-R0321 applies unchanged.
- **MOVEM's own data-access alignment coverage is now 100% complete**
  across every addressing mode, both directions (read/write), both
  sizes (word/long), including the Predecrement forms' own reversed
  bit order and decrement-before-write/write-before-decrement
  semantics (unchanged from R0307/R0308).
- **The disclosed non-atomic partial-transfer policy (R0306) is
  preserved exactly**: registers already transferred before a
  mid-loop Address Error trap remain transferred (or, for the write
  direction, already-written bytes remain written) - the trap does
  not roll back prior iterations, matching the SAME disclosed policy
  that already governed ordinary Memory-access failures for this
  family before this Release.
- **`movem_l_re_pd_transfer`'s own two-write ordering (low word at
  `ea+2` first, high word at `ea` second) is preserved exactly**, now
  with each write independently subject to the alignment check.
- **The data-access Address Error rollout campaign's own disclosed
  871-call-site scope (established at R0311/ADR-0011, inventoried
  precisely at R0312's own Gate 0) is now 100% COMPLETE.** The 21
  further ambiguous SP-relative implicit push/pop sites remain a
  SEPARATE, explicitly disclosed, still-open question - never counted
  in the 871, and not addressed by this Release.
- No bus-cycle timing is modeled for the trap itself (unchanged
  posture, every Release in this campaign).
