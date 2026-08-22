# R0301 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate, with an
explicitly disclosed scope boundary** (Manifest Sec 4.2).

- Encoding: fixed single-word opcodes, verified against the already-
  documented `0x4E70`-`0x4E77` reserved sub-range.
- **RESET's own real effect (pulsing the external RESET line for
  connected peripherals) is entirely OUT OF SCOPE**: this codebase
  does not model any external bus or peripheral state. RESET's own
  handler implements the FULL correct behavior for the portion of its
  own effect that lies within scope (the privilege check and `pc`
  advancement) and nothing more, disclosed explicitly rather than
  silently presented as a complete implementation.
- **STOP's own "halt fetching until interrupt" effect is OUT OF
  SCOPE**: `am_cpu_execute_instruction` is a single per-call decode-
  and-execute step, not a continuously-running loop (ADR-0006), so
  there is no state for STOP to meaningfully "halt" in. STOP's own
  `sr`-load half IS fully implemented and tested.
- No bus-cycle timing is modeled (unchanged posture, every prior
  Release).
- No odd-address (Address Error) checking is performed (unchanged
  posture, every prior Release).
