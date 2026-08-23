# R0352 — Accuracy Classification

**Classification unchanged from ADR-0013 Decision 3 (Sec 17.6),
restated for the wired machine:**

- **Cycle-accurate**: instruction totals (exact cells; maxima and
  conventions charge as published, a recorded convention) and the
  placement of boundary events. After R0352, `timing.cck` at any
  instruction boundary on an uncontended bus is exactly the sum of the
  documented totals divided by two, plus documented parity waits.
- **Event-accurate** (order preserved, exact CCK approximate, pending
  bus-trace evidence — H-2, H-3, H-6, H-7): the placement of bus cycles
  and idle clocks inside an instruction; therefore the number of
  even-slot phase waits an instruction incurs and the exact CCK of its
  boundary on a contended bus; exception-entry duration.
- **New conventions registered by this Release**: **X-C6** (a
  Group-0-consumed execution whose granted bus time exceeds its
  published cost charges no remainder; total = time granted — the
  disclosed resolution of H-8's named consequence, gated by the
  `4·(r+w) ≤ n` invariant); **X-P15** (the reset sequence performs 4 of
  its documented 6 reads; the missing pair is S-1's handler prefetch).
- **Disclosed interim posture**: STOP executes without halting until
  R0353 (ADR-0015 D10/D11); the boundary poll is vacuous until R0353.
- The determinism property is preserved as state-equality (ADR-0015
  D8); wiring pointers are identity, asserted for topology and
  constancy, excluded from state comparison.
