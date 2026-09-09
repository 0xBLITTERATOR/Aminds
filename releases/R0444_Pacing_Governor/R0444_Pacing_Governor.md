# R0444 — Platform Output: pacing / the Real-Time Governor

**Status:** **SHIPPED — target-validated 2026-09-09 (`docs/gate5_reading.md`,
`tests/target/01-R0444_target.log`): capacity 117 ≥ 115, overhead 0.01× ≤
0.03×, paced 1.00×, underruns 0, flip accepted, bands clean; valid (`none`
123×4 flat, `throttled = 0x0`). D5's pre-declared consequence: merged to main
`--no-ff`, RTF-3 CLOSED, Historical Boot opens. D4(d)'s elastic gain NOT
discharged (one sample/field vs a measured ~5.2 % mismatch → ring saturates,
`final_fill = 4095`): R0447.** ADR-0052 RATIFIED 2026-09-08; image
kernel8.img 521,320 bytes sha 8a8b4c2c. The missing Platform Output component — paces the free-running model
(ADR-0044 D3) to real Amiga rate, completes the Custom Chipset milestone's
Platform Output track, closes RTF-3 after measurement (against the corrected
**1.15×** criterion), and enables the Historical Boot milestone. **Milestone:**
Custom Chipset — Platform Output. **Design owner:** the Platform Output ADRs
(ADR-0044 D3 deferred the governor + double-buffering here). **Model policy:**
Opus for Gate 2 (new architectural mechanism with two ratified deferrals being
decided — rule-13). Gate 0 record: `docs/research_gate0.md` (F-PG1…F-PG4).

## Objective

Make the virtual machine present at **real Amiga rate** instead of
as-fast-as-possible: a Real-Time Governor that paces the model to a physical
clock and reconciles field/sample production with the board's display refresh
and audio consumption — at an *optimized* cost (double buffering + efficient
present, efficient copies, low-cost elastic resampling).

## Scope

IN (as ADR-0052 will fix it): the governor/pacing loop; the physical-clock
decision (own-the-scan-out vs lock-to-display, F-PG1); the double-buffering +
present policy the clock decision implies (F-PG3, under the cost mandate); the
elastic-audio policy (F-PG2); the R-PO/bring-up stage measuring
busy+output+pacing and the governor's own cost.

## Exclusions

The model; the Display Representation and the sink boundary; the shipped draw
path (R0442 colour LUT) and the collision LUT (R0443); the audio tap/mix (R0438
— pacing consumes its output); dirty-line skipping and Q-DN-COST (RESERVED,
trigger Historical Boot or real software < 1.15×); multicore (HOLD).

## Pre-declared target acceptance (Francesco, 2026-09-08)

- **Acceptance:** busy + output + pacing **≥ 1.15×** (the corrected §4.5.1
  criterion; 1.25× is stale).
- **Cost mandate:** the governor's own cost **≤ 0.03×** of the busy machine.
- **Failure branch:** < 1.15× or governor cost > 0.03× → **not shipped**,
  precedent measured, **governor optimization before any other lever**.
- **On success:** RTF-3 **CLOSES**; **Historical Boot opens** as the next
  milestone.

## Completion criteria

Gate 0 (done); Gate 1 (ADR-0052, deciding F-PG1/F-PG2 + the buffer/present
policy under the cost mandate; blind Gate 2; ratification is Francesco's);
Gate 3 (implement); Gate 4 (verify; bounds); the target session (Francesco's:
busy+output+pacing + the governor cost); Gate 5 (acceptance against 1.15× and
the ≤0.03× mandate).

## Gate plan

- **Gate 0 (2026-09-08, complete):** `docs/research_gate0.md`.
- **Gate 1:** `docs/adr/0052-real-time-governor.md` (the two deferral decisions
  + governor design); blind Gate 2; ratification Francesco's (§6.3).
- **Gate 3-5:** implement, verify, target session, freeze.
