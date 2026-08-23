# R0326 — Accuracy Classification

**Classification (Manifest Sec 17.6 / Sec 4.2): the published values are
exact transcriptions of the primary source's per-instruction totals —
cycle-accurate as data — with three disclosed, machine-readable
qualification classes and no claim of any kind about placement or
charging.**

This Release publishes numbers; it charges nothing. The machine's
observable execution timeline is byte-for-byte identical before and
after R0326 (no wiring, no clock interaction), so the classification
below describes the *data* the CPU exposes, exactly as ADR-0013
Decision 3's amended accuracy split requires, ahead of the Release that
will charge it.

- **`EXACT` publications are cycle-accurate data.** Each `n(r/w)`
  equals one cell (or one documented formula evaluated with the
  execution's own parameter) of the M68000 User's Manual Section 8
  tables as transcribed in F-10. `n` is the zero-wait, 4-clock-bus-cycle
  total; `r`/`w` are word bus-cycle counts (a 32-bit access is two —
  ADR-0013 3(a)). Nothing is rounded, scaled, or interpolated.
- **`MAXIMUM` publications are a recorded convention, not a claim of
  exactness** (ADR-0013 3(c)): where the source tabulates a maximum
  (DIVS 158, DIVU 140 — "less than 10% difference"; the starred
  Table 8-8 long forms), the maximum is published and will be charged.
  In R0326's proof set: DIVU's success path.
- **`CONVENTION` publications are event-accurate for their forms**, each
  under a numbered, disclosed rule with a verification trigger:
  - **X-C1 (STOP):** printed 4(0/0) is unreproducible without prefetch
    (S-1) — the model's two real fetches are 8 clocks of bus time.
    Published 8(2/0). This resolves, without silent clamping, the
    negative-remainder defect ADR-0013 3(c) named for this Release.
  - **X-C2 / H-8 (Address-Error-consumed executions):** the entry cost
    50(4/7) alone is published; the aborted instruction's pre-fault
    clocks are undocumented and unrepresented. Trigger: bus-trace
    evidence.
- **`UNAVAILABLE` is a disclosed absence, never an approximation:** the
  executed form's data has not been attached yet (rollout state). It is
  guaranteed fresh — a stale value can never present itself as current
  (the row gate + dispatcher backstop, spec Sec 4.3).
- **The documented `r`/`w` versus the model's actual access stream:**
  for most forms they coincide and the instrumented cross-check asserts
  it. For the class-P forms (spec Sec 8.4) the documented counts include
  a fetch the no-prefetch model does not perform (disclosed
  simplification S-1); the published totals `n` remain the exact
  documented values, and each divergence is recorded per form with its
  expected-actual. The actual access *stream* for those forms is
  event-accurate.
- **Not claimed, by scope:** intra-instruction placement of bus cycles
  and idle clocks (H-2 — untouched by this Release); interrupt-entry
  duration (H-6 — vectors 24–31 publish nothing here); reset-sequence
  cost (ADR-0013 C(i)); any relationship between these numbers and the
  machine clock (the bus-wiring Release / ADR-0015 charges them; only
  then do ADR-0013's cycle-accurate-totals guarantees become machine
  behavior).
- **Transcription integrity:** every constant cites its cell; the
  acceptance tests hold an independent transcription of the same cells
  in a different shape; the four flagged cells (three from F-10's own
  notes plus RTR 20(2/0), found semantically impossible at this Gate 0)
  carry no data until re-checked against the page image or covered by a
  batch-registered numbered convention (spec Sec 8.3).
