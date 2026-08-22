# R0319 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate, with an
explicitly disclosed scope boundary** (Manifest Sec 4.2).

- The Group-0 exception frame pushed by a data-access trap is produced
  by R0310's own `am_cpu_raise_address_error`, reused verbatim via
  R0311's own wrapper functions - every accuracy classification point
  already established for R0310-R0318 applies unchanged.
- **Scoped to exactly 45 handlers** (MULU/MULS/DIVU/DIVS/CHK's own
  entire memory-form family, all read-only, word-only). Roughly 105
  word/long data-access call sites remain unchecked after this
  Release - a disclosed, tracked, in-progress rollout campaign.
- **CHK's own two-exception ordering is correctly modeled**: an
  Address Error on the source read strictly precedes and preempts any
  possible CHK bounds violation, matching real MC68000 hardware
  precisely - a bus fault during operand fetch always takes priority
  over a subsequent instruction-semantic trap that never gets the
  chance to evaluate.
- DIVU's/DIVS's own separate zero-divide exception (an existing,
  unrelated mechanism) is similarly preempted by an Address Error on
  the source read, by the same early-return structure - not
  separately tested in this Release, since the mechanism is identical
  to CHK's own case and CHK's own test already demonstrates it.
- No bus-cycle timing is modeled for the trap itself (unchanged
  posture, every prior Release).
