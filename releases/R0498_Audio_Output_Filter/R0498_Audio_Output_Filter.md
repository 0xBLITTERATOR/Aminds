# R0498 — The audio output's low-pass filter: the residual crackle, traced and specified

**OPENED 2026-09-24** under Manifest §28.3, out of register row **R-AUD1**'s
fifth reading (Francesco, 2026-09-24: the gaps are gone, *"sento comunque
ancora piccoli scoppiettii audio, specialmente nella parte iniziale"*, and
the host rendering of the machine's own samples crackles the same way, while
Amiberry's is softer). Owner: Custom Chipset. **An investigation +
architecture release: it measures and proposes; it changes nothing in
`src/` until A1 is ratified.**

## Gate 0

`docs/gate0_research.md`. In one paragraph: the crackle survives in a
stream that never touches the HAL, so the two HAL suspects are excluded by
his own evidence; the stream is a zero-order-hold staircase of the demo's
own 8-bit data (plateaus of 2–6 taps, large steps at whole multiples of the
plateau, **none** coinciding with a DMACON/volume/period write), which is
what Paula's DAC emits and what ADR-0029's and ADR-0045's transcribed arcs
produce; what is missing is the **anti-aliasing low-pass filter node00ED
and node00EE describe as part of the system**, whose response Figure 5-5
gives. Rendered over the same 72 s: as shipped **11,272** steps above 4,000
and a largest step of **11,652**; at Figure 5-5's shape (five poles, 5 kHz)
**0** and **2,748**; at one pole/4.4 kHz, 68 and 4,631.

**New architecture** (§6.3): a stage that did not exist, with its own
state, in the machine's audio output path — and its *placement* is itself
an architectural question, because Francesco's brief proposed Platform
Output and the amendment argues for the machine. So: **ADR-0045 Amendment
A1 PROPOSED**, blind Gate 2, his ratification. Gate Model Policy:
escalated — the amendment's Gate 2 on the named `gate-architecture-review`
subagent. *(Model in force: Opus 5 (1M context); rule 14.)*

## Gate 1 — what this release produces

- `docs/gate0_research.md` and the three listening renderings in
  `/home/francesco/Aminds_listen/` (outside the repository: they are
  content).
- **ADR-0045 Amendment A1 (PROPOSED)** in `docs/adr/0045-paula-audio-output.md`.
- `docs/gate2_blind_review.md` when the review returns.

## Gates 3–5

Not this release's unless A1 is ratified as drafted, in which case A1.5's
bounds are its Gate 3 and this release carries it; if Francesco prefers
the one-pole shape or the Platform Output placement, the amendment is
redrafted first.

## What Francesco is asked

1. **Ratify or reject ADR-0045 A1** (A1.D1–A1.D5, convention C-AU1).
2. **Listen to the three WAVs and choose the shape** — measurement cannot
   settle that: `demo_intro_host_r0496.wav` (as shipped),
   `demo_intro_bw5000.wav` (Figure 5-5's own curve, A1.D2),
   `demo_intro_rc4400.wav` (the one-pole alternative).
3. The placement: the amendment argues the filter belongs to the machine,
   not to Platform Output, against his brief's proposal — A1.3 states
   both cases; the call is his.
