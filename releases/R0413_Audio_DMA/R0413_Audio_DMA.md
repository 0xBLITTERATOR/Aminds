# R0413 — Audio DMA

**Status:** OPEN, at Gate 2 — **Date:** 2026-08-28 — **New ADR:**
ADR-0029 (Proposed) — **Model:** session default; Gate 2 via
`gate-architecture-review`; Gate 3 escalation per rule 13.

## Scope

The Paula phase's first release: the four audio channels as Figure
5-8's state machines — registers, slot-served requests, counters,
interrupts (backbone reused), attach dataflow, direct mode. NO
audio output device (the DAC path stored-not-consumed). Phase
decomposition decided at Gate 0: audio → disk → serial → ports.

## Gate history

- **Gate 0 (2026-08-28):** research record under the protocol —
  209-node union dispositioned; **Figure 5-8 fetched (a GIF
  invisible to the text layer — A-iv's first live catch since the
  guide) and transcribed arc by arc**, the one print ambiguity
  (the 011→000 exit) resolved at 3× magnification on
  complementarity + prose; SRC-4 recorded (web/print stereo-side
  conflict); F-AU1…F-AU12.
- **Gate 1 (2026-08-28):** ADR-0029 + design (the third engine
  class; CC-22's disclosed timing compression; attach as
  register-observable dataflow; the manual-mode entry inside the
  same machine).
- **Gate 2:** in progress. **The ADR-0008 Exec-Architecture
  principle ratification is DUE at this Gate 2 (§3's owed list).**
