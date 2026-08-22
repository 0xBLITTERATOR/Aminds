# R0305 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate** (Manifest
Sec 4.2).

- Encoding: derived by direct substitution into R0304's own already-
  frozen `Dy,Dx` base MATCH, verified against known real-hardware
  opcode values before implementation.
- Result value (16-bit quotient/16-bit remainder pair), N/Z flags,
  the zero-divide trap, the quotient-overflow abort, and the address
  computation for all ten new source forms are all fully and
  correctly implemented.
- **With this Release, `DIVU.W`/`DIVS.W` are 100% COMPLETE across
  every valid source addressing form** (Dy,Dx plus all ten `<ea>`
  forms) — no remaining scope gap for either mnemonic's own source
  operand. Combined with MULU's/MULS's own R0303 completion, this
  codebase's entire arithmetic mnemonic set (ADD/SUB/CMP/MULU/MULS/
  DIVU/DIVS) has no remaining addressing-mode gap.
- No bus-cycle timing is modeled (unchanged posture, every prior
  Release). Real MC68000 hardware executes DIVU/DIVS in a heavily
  data-dependent number of cycles, further lengthened by any
  addressing-mode's own effective-address calculation time — this
  codebase models the result value and trap/abort behavior only, not
  timing.
- No odd-address (Address Error) checking is performed (unchanged
  posture, every prior Release) — the ten new `<ea>` forms compute
  addresses without alignment verification, matching every prior
  Memory-accessing handler's own current posture.
