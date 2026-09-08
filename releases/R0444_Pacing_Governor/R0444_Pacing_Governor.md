# R0444 — Platform Output: pacing / the Real-Time Governor

**Status:** **ADR-0052 RATIFIED 2026-09-08; Gates 3-4 COMPLETE on `release/r0444-pacing-governor` (pushed) — HANDED OFF for the target session.** Cross builds + host verify green (129 suites; sizeof unchanged, model untouched); kernel8.img 521,320 bytes sha 8a8b4c2c; diff only src/hal/rpi4/. Hand-off: `docs/gate4_handoff.md`. Gate 5 reads D5: capacity >= 1.15x (<=> overhead <= 0.03x) + paced ~1.0x -> RTF-3 CLOSES + Historical Boot opens; else not shipped + optimize governor. The missing Platform Output component
RATIFICATION (Francesco's).** Two blind Opus reviews: attempt 1 FAIL (1 BLOCKING
— the acceptance metric was incoherent, fixed by measuring capacity with the
real-time waits excluded), attempt 2 PASS WITH CONDITIONS (all applied).
`docs/gate2_review_attempt1.md`. The missing Platform Output component — paces the free-running model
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
