# R0456 — Presentation coherency: the paced present cleans what it flips, and every presenting stage starts from a clean slate

**Status:** **FROZEN 2026-09-11 (Gate 5).** Merged to `main` as `11b69b79`.
- **Target-validated by Francesco:** boot 1 was clean on screen
  (`docs/gate4_target_boot1.md`). Boot 2 read capacity 125 ≥ 115, binding
  and valid (`docs/gate4_target_boot2.md`).
- **After the merge:** `verify` exit 0. The default cross image is
  byte-identical to the validated one.
- **ADR-0052 A1's history** is in `docs/adr_history.md`.

The gate record below is the release's history as it was written.

*Earlier status:* OPENED 2026-09-11, from R0449's target session.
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
- **Gate 2 attempt 2:** FAIL, bounded. Revision 3 applied it.
- **Gate 2 attempt 3: PASS WITH CONDITIONS.** Revision 4 applies N-6 (the
  paced R-PO run re-arms the audio instrument) and the ten minors.
- **Francesco fixed the binding bar on 2026-09-11: capacity ≥ 1.15×**
  ("Fissiamo la soglia a 1.15x").
- **RATIFIED by Francesco 2026-09-11** ("ratifico R0456"), with A1.7 as
  recommended. Gate 3 on Sonnet is next.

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

**IN:** ADR-0052 Amendment A1, **revision 3**, is the specification. In
the form it specifies:
- the clean runs inside `am_fb_rpi4_flip`, keyed on its `parity`
  argument, before any early return (the single-buffer fallback
  included), with the audio wait hook every 1,024 lines;
- the clear runs inside `am_fb_rpi4_init`: the whole allocation, in every
  stage, by construction;
- `CTR_EL0` gives the stride, and an init check covers the alias bits;
- the driver records the last flipped parity, and `gov_prime` starts on
  the other half;
- `main.c` clears `g_gapo_armed` before the R-PO paced run (N-6), prints
  `fifo_empty_drains` and `max_drain_gap_us` on its line, and re-words
  its printed D5 rule to the fixed bar (capacity ≥ 1.15×);
- the source-level check clause, with its mutation pair.

**OUT:** the model; the R0436 bands stage's own one-shot flush (it never
flips, and it is unchanged); vblank-timed flips (D2's refinement); the
Normal Non-cacheable mapping (A1.4(b), with its trigger).

## Evidence already in hand

- Diagnostic images from `research/r0456-diag-clean-ks` (`7c1e25f4`) and
  `research/r0456-diag-clean-rpo` (`b8738ce7`), never merged. They clean
  at the call site; the clean itself is the same.
- **Boot 3:** the Kickstart diagnostic, clean and photographed. The scale
  stage's `max_drain_gap_us` read 82 µs with the clean against 22–23 µs
  without. **The scale draws nothing, so this is a floor of the clean's
  core cost, not its cost on a drawing stage.**
- **Boot 4** (the R-PO diagnostic): if run, a **preliminary** in-session
  overhead delta (A1.3). Pending.

## Gates

- **Gate 0:** `docs/research_gate0.md`.
- **Gate 1:** ADR-0052 A1, revision 3.
- **Gate 2:** attempts 1 and 2 FAIL, bounded; attempt 3, a verification
  pass, is next.
- **Ratification:** Francesco's, with A1.7's decisions: the binding cost
  bar, what ships if it fails, and C-PC1.
- **Gate 3:** the main session, in the form above.
- **Gate 4:** the host checks, plus **ADR-0052 A1.3's pre-declared
  reading**, which is authoritative here:
  - validity and the pinned baseline;
  - the binding bar Francesco chooses;
  - the in-image attribution rule;
  - the audio reading on a drawing stage;
  - the on-screen expectations.
- **Gate 5.**

R0449 freezes after R0456 ships and its Kickstart image is re-read clean
(Francesco's rule: no freeze until the on-screen result is clean).
