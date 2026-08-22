# R0321 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate, with an
explicitly disclosed scope boundary** (Manifest Sec 4.2).

- The Group-0 exception frame pushed by a data-access trap is produced
  by R0310's own `am_cpu_raise_address_error`, reused verbatim via
  R0311's own wrapper functions - every accuracy classification point
  already established for R0310-R0320 applies unchanged.
- **MOVE SR's own privilege-then-alignment ordering is correctly
  modeled**: on real MC68000 hardware, a privilege check on a
  supervisor-only instruction happens before any operand access is
  even attempted, matching this codebase's own existing (unchanged)
  `enforce_supervisor_or_raise_privilege_violation` ordering exactly.
- **Two-sided Memory-form pairs (ADDX/SUBX/CMPM) are correctly
  checked independently on each side.**
- **Scoped to exactly 32 handlers.** MOVEM's own 6 shared helpers (7
  call sites) remain explicitly unconverted, disclosed as a deferred,
  not silent, gap - the last piece of the campaign's own 871-site
  scope, pending its own small design step.
- No bus-cycle timing is modeled for the trap itself (unchanged
  posture, every prior Release).
