# R0323 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate, with an
explicitly disclosed scope boundary** (Manifest Sec 4.2).

- The Group-0 exception frame pushed by a data-access trap is produced
  by R0310's own `am_cpu_raise_address_error`, reused verbatim via
  R0311's own wrapper functions - every accuracy classification point
  already established for R0310-R0322 applies unchanged.
- **Address Error's own data-access coverage is now 100% complete**,
  including the SP-relative implicit push/pop family - matching real
  MC68000 hardware precisely: an odd stack pointer at the moment of a
  PEA/JSR/BSR/RTS/RTR/RTE/LINK-driven bus cycle genuinely does fault
  on real silicon, exactly as this codebase now models.
- **The trap machinery's own frame push/pop remains deliberately
  UNCHECKED** - a disclosed, explicit, unchanged posture (present
  since R0310), not a new gap this Release introduces. Real hardware's
  own behavior when the exception-frame push ITSELF faults (a genuine
  double bus fault) is the CPU halting - a state this codebase does
  not model and is not part of the current Roadmap scope.
- No bus-cycle timing is modeled for the trap itself (unchanged
  posture, every Release in this campaign).
