# R0303 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate** (Manifest
Sec 4.2).

- Encoding: derived by direct substitution into R0302's own already-
  frozen `Dy,Dx` base MATCH, verified against known real-hardware
  opcode values before implementation.
- Result value (32-bit product), N/Z flags, the unconditional V/C
  clear, and the address-computation for all ten new source forms are
  all fully and correctly implemented.
- **With this Release, `MULU.W`/`MULS.W` are 100% COMPLETE across
  every valid source addressing form** (Dy,Dx plus all ten `<ea>`
  forms) — no remaining scope gap for either mnemonic's own source
  operand.
- **DIVU/DIVS are not implemented** — deliberately excluded, unrelated
  mechanism.
- No bus-cycle timing is modeled (unchanged posture, every prior
  Release). Real MC68000 hardware executes MULU/MULS in a data-
  dependent number of cycles, further lengthened by any addressing-
  mode's own effective-address calculation time — this codebase
  models the result value only, not timing.
- No odd-address (Address Error) checking is performed (unchanged
  posture, every prior Release) — the ten new `<ea>` forms compute
  addresses without alignment verification, matching every prior
  Memory-accessing handler's own current posture.
