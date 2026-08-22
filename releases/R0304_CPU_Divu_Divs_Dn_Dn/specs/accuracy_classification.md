# R0304 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate** (Manifest
Sec 4.2).

- Encoding: fixed opmode fields (`011`/`111`) within OR's own already-
  documented `1000` top nibble, verified via the identical opmode-
  bit-8 substitution formula MULU's/MULS's own R0302 already proved.
- Result value (16-bit quotient/16-bit remainder pair), N/Z flags,
  the zero-divide trap, and the quotient-overflow abort are all fully
  and correctly implemented for the `Dy,Dx` register-direct source
  form.
- **Scoped to `Dy,Dx` only**: the remaining ten `<ea>` source forms
  are not yet implemented — a disclosed scope gap, not a silent one,
  matching CHK's own R0298 -> R0299 and MULU's/MULS's own R0302 ->
  R0303 precedent.
- No bus-cycle timing is modeled (unchanged posture, every prior
  Release). Real MC68000 hardware executes DIVU/DIVS in a heavily
  data-dependent number of cycles (division is one of the slowest
  MC68000 instructions, with a cycle count that depends on the
  operand magnitudes) — this codebase models the result value and
  trap/abort behavior only, not timing.
- No odd-address (Address Error) checking is performed (unchanged
  posture, every prior Release) — not applicable to this Release's
  own register-direct-only source form in any case.
