# R0456 — Presentation coherency: the paced present cleans what it flips, and every presenting stage starts from a clean slate

**Status:** OPENED 2026-09-11, from R0449's target session.
- **Gate 0 is complete in substance:** a diagnosis confirmed on the board
  by a diagnostic image (`docs/research_gate0.md`).
- **Gate 1:** ADR-0052 Amendment A1 PROPOSED 2026-09-11.
- **Gate 2 attempt 1: FAIL, bounded** (three citations; conditions on the
  audio during the clean, the cost bar, comparability, sources, the clear
  by construction, on-screen expectations, Amends and register).
- **Revision 2 applies it:**
  - the clean moves into `am_fb_rpi4_flip`, with the audio hook every
    1,024 lines;
  - the clear moves into `am_fb_rpi4_init`;
  - a pre-declared reading with a validity rule and a pinned baseline;
  - the binding bar is put to Francesco (A1.7).

**Milestone:** Historical Boot (a Platform Output behaviour, under
ADR-0046's classification rule).

**Why a release** (Manifest §28.3): the change needs "new technical
specifications" (ADR-0052 A1) and "new acceptance tests" (A1.3's reading).
The clause's "a validated machine behavior changes" applies only by
analogy, since this is Platform Output (ADR-0052's paced present has been
shipped and target-validated since R0444). *[Corrected 2026-09-11, Gate 2
attempt 1 B-1b.]*

## Objective

Every field the Pi presents shows exactly what the model computed:
- no stale cache lines from earlier stages (G4T-F1);
- no alternation between a drawn half and an untouched one (G4T-F2).

The machine model does not change.

## The findings it answers

- **G4T-F1** (R0449 boot 1, `../R0449_Kickstart_Cold_Start/docs/gate4_target_boot1.md`):
  dynamic streaks one or two cache lines long on Kickstart 1.3's hand
  screen.
  - The governor flips to the just-drawn half without cleaning it to the
    PoC. The framebuffer is Normal write-back memory, so the GPU scans
    out whatever RAM holds.
  - Confirmed in boot 3 (`gate4_target_boot3.md` and its photograph): the
    streaks vanish with a clean before every flip.
- **G4T-F2** (boot 3): R0436's eight bands flash while the scale plays.
  R0436 draws them into one half, and the scale's flips alternate that
  half with the other, untouched one.

**The decision R0436 deferred.** R0436's D4 VERIFY (commit `3b7e5295`)
recorded the same symptom at its first bring-up: "torn/stale streaks where
[eviction] had not [happened]". It left the continuous-display choice open:
"this per-frame clean vs. mapping the framebuffer non-cacheable /
write-combining is the pacing release's decision". R0444, the pacing
release, did not take it. §1.3 of its spec adapted `am_fb_rpi4_flush` to
the back half, but its §3 (the loop) never calls it. R0456 takes the
decision.

## Scope

**IN:**
- ADR-0052 Amendment A1:
  - (a) the drawn half cleaned to the PoC before every flip;
  - (b) both halves cleared and cleaned at the start of every stage that
    presents through the governor (the scale, R-PO +pacing, Kickstart);
  - (c) the Normal-NC / write-combining mapping, weighed as the
    alternative;
- the implementation in `src/hal/rpi4/`: `am_fb_rpi4_clear`, and the
  clean in `gov_present_and_track`;
- the target reading: the Kickstart image, plus R-PO with the clean
  against R0449 boot 2's figures.

**OUT:** the model; ADR-0044 D3's free-running single-buffer stages (the
R0436 bands stage already flushes); vblank-timed flips (ADR-0052 D2's
refinement).

## Evidence already in hand

- Diagnostic images from `research/r0456-diag-clean-ks` (`7c1e25f4`) and
  `research/r0456-diag-clean-rpo` (`b8738ce7`), never merged.
- **Boot 3:** the Kickstart diagnostic. Clean, photographed. The scale
  stage's `max_drain_gap_us` was 82 µs with the clean, against 22–23 µs
  without it: a first sight of the clean's cost.
- **Boot 4:** the R-PO diagnostic, the cost against boot 2. Pending
  (Francesco).

## Gates

- **Gate 0:** `docs/research_gate0.md`.
- **Gate 1:** ADR-0052 A1.
- **Gate 2:** blind review (Opus: an amendment to a ratified Platform
  Output decision).
- **Ratification:** Francesco's.
- **Gate 3:** the diagnostic's two edits generalised to every presenting
  stage.
- **Gate 4:** host checks plus Francesco's target reading. Pre-declared:
  - the hand screen matches the host frame (photograph);
  - no band flashing during the scale;
  - R-PO +pacing capacity ≥ 115 and governor overhead ≤ 0.03× (ADR-0052
    D5's own bars), measured against R0449 boot 2's 127 and 0.02×.
- **Gate 5.**

R0449 freezes after R0456 ships and its Kickstart image is re-read clean
(Francesco's rule: no freeze until the on-screen result is clean).
