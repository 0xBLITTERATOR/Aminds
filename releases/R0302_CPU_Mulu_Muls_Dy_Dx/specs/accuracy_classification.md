# R0302 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate** (Manifest
Sec 4.2).

- Encoding: fixed opmode fields (`011`/`111`) within AND's own
  already-documented `1100` top nibble, verified against AND.L/OR.L's
  own already-frozen opmode encoding.
- Result value (32-bit product), N/Z flags, and the unconditional V/C
  clear are all fully and correctly implemented for the `Dy,Dx`
  register-direct source form.
- **Scoped to `Dy,Dx` only**: the remaining eleven `<ea>` source forms
  are not yet implemented — a disclosed scope gap, not a silent one,
  matching CHK's own R0298 -> R0299 precedent.
- **DIVU/DIVS are not implemented** — deliberately excluded, since
  division introduces its own new trap mechanism unrelated to
  multiplication's width-widening mechanism.
- No bus-cycle timing is modeled (unchanged posture, every prior
  Release). Real MC68000 hardware executes MULU/MULS in a data-
  dependent number of cycles (proportional to the number of `1` bits
  in the source operand) — this codebase models the result value only,
  not timing.
- No odd-address (Address Error) checking is performed (unchanged
  posture, every prior Release) — not applicable to this Release's own
  register-direct-only source form in any case.
