# R0447 — Audio rate match: the PWM drains at the model's tap rate

**Status:** **TARGET-VALIDATED 2026-09-09 — ALL FOUR CRITERIA PASS; Gate 5 (merge) done;
C-AO-R1 RATIFIED by Francesco 2026-09-10 ("ratifica di C-AO-R1"). RELEASE CLOSED.** *Erratum (found 2026-09-10 by R0448): the last commit left `audio_drain_cb` inside the R-PO stage's `#ifndef AM_ENGINE_PROFILE` block while referencing it from the R0438 stage, so the ENGINE-PROFILE cross build of main did not compile from the merge until R0448 moved the definition; the shipped default image was unaffected. This release's Gate 4 built only the default configuration for its last two images — the two-configuration build is part of every cross-build Gate 4 from here.* Criterion 3 passed on boot 10
(`tests/target/07-R0447_target.log`): the paced scale with the flip is clean
by ear once the audio drain runs inside the flip's mailbox wait
(`fifo_empty_drains` 0, worst inter-drain gap 29 µs), and the same run
without it crackles (7 empty-FIFO drains, worst gap 1,846 µs) — the cause
measured, not inferred. Criterion 1's better instrument is the resampler's
steady-state step (0.9996–1.0001: the PWM consumes within ±0.05 % of the
tap's rate; the 3 s-window print is biased low by the ring's pre-fill).
Boots 1–10 are the release's record. *Earlier status:* **BOOT 3 PASSES criteria 1, 2 and 4 (`tests/target/03-R0447_target.log`):
the paced run delivers 2,105,122 of 2,105,650 pairs (99.975 %), `ring_dropped`
352 (start-up), `final_fill` 2125, `underruns` 0; the residual is the PWM
0.12 % slow (elastic drops 66/s, inside the proportional clamp); the drain-rate
print's −1.0 % is the 3 s-window method (R0438 showed the same at 1024), not
the clock; governor overhead 0.01×, paced 1.00×, busy+output 124 → 122 (the
audio column now carries the real delivery cost, pre-stated). WAITING on
criterion 3 — Francesco's listening — and on his ratification of C-AO-R1 (487
levels at 55,441 Hz); then Gate 5 (merge).** Opened 2026-09-09 from R0444's
Gate 5 reading (the audio ring saturates in paced mode). **Milestone:**
Custom Chipset — Platform Output. **Design owners:** ADR-0046 D3/D5 (the
DAC-clock deferral and the range/divisor VERIFY), ADR-0052 D3 (the elastic
controller — its "~5 %" premise corrected by annotation). **Model policy:**
main session for every Gate (no new architecture). **Ground truth:** the
board's own numbers (R0438/R0444 captures), the driver's constants, ADR-0046
D2's K = 64.

## Objective

Make the PWM consume stereo pairs at the rate the model produces them at
real time: 3,546,895 / 64 = 55,420 pairs/s. Today it consumes 26,367 (54 MHz
/ 2 / 1024) — a 2.10× mismatch that saturates the ring under the Real-Time
Governor and drops ~52 % of samples. With the oscillator undivided and a
range of 974 the device drains 55,441 pairs/s (+0.038 %), a residual the
existing elastic controller absorbs with ~21 duplicates per second.

## The convention — C-AO-R1 (RATIFIED by Francesco 2026-09-10)

**Output sample format on the Pi 4 analogue path: 487 PWM levels per channel
(8.93 bits) at 55,441 samples/s per channel, PWM clock 27 MHz (54 MHz / 2).**
Was: 1024 levels (10 bits) at 26,367/s. Reason: the rate must match the
model's tap (a fidelity requirement — every produced sample is played, none
dropped); the 974-level / 54 MHz-undivided form (9.93 bits) was tried first
and the board did not run the PWM at that clock (boot 1: 38 pairs/s), so the
pre-declared fallback at the same rate is the convention. The resolution
loss against R0438's 10 bits is 1.07 bits; Paula's own samples are 8-bit
(× 6-bit volume), and the carrier moves from 26.4 kHz to 55.4 kHz.

## Scope

`src/hal/rpi4/am_audio_rpi4.c`: `AM_AUDIO_RPI4_CM_DIVI` 1, `PWM_RANGE` 974
with the derivation, `sample_to_pwm` scaled to the range,
`am_audio_rpi4_reset_counters`; `am_audio_rpi4.h`: the prototype;
`main.c`: the R0438 stage prints the measured drain rate; the R0444 pacing
stage zeroes the counters before the paced run and prints that run's own
`drops / dups / ring_dropped / produced / drained / final_fill / underruns`
with the reading rule. Annotations: ADR-0046 D5 (VERIFY completed), ADR-0052
D3 (erratum: the mismatch was 2.10×, not ~5 %; the controller is adequately
sized only after the rate match). The release folder; the state file.

## Exclusions

The model (K = 64 stays — ADR-0046 D2); the elastic controller's algorithm
(unchanged; it is now correctly sized); the display path; heap.

## Scope extension after boot 2 (recorded, §6.5 argued)

Boot 2 met criterion 1 in substance (the clock runs at the matched rate;
the −1.0 % is the same instrument offset R0438 showed) and failed criterion
2 for a reason outside the driver's clock: **the paced machine did not
deliver samples to the FIFO fast enough.** Two sites, both in the target's
current main loop (`guest.c`'s measure loops and `main.c`'s governor):
`DRAIN_EVERY 4096` steps (R-PO's "opportunistic" cadence, written when audio
quality was explicitly not the point) and the throttle busy-wait that spins
up to ~3 ms per field without draining. Both are the same requirement the
rate match exists for — every produced sample played — so they belong to
this release, not to a new one; the cadence becomes a derived constant
(FIFO 8 pairs / 144 µs at 55,420 → 32 steps ≈ 45 µs) and the busy-wait
drains. Third, the elastic correction is made proportional and clamped
(ADR-0052 D3's "gain tuned as the D4(d) VERIFY"): one sample per field
covers the nominal +0.038 % but not a real −1.0 %; `(|fill − target| >> 7)`
per field, at most 16 (800/s ≈ 1.4 %), covers either sign. Consequence for
R-PO's cost figures: the audio column now carries the REAL delivery cost
(a drain call every ~45 µs, < 0.1 % of the run) — later readings are not
comparable with earlier ones on that column, stated.

## Acceptance (target, pre-declared)

1. `[R0447] drain rate over the ~3 s` reads **55,441 ± 1 %**. *Boot 1
   (DIVI 1 / 974): 38 pairs/s — FAILED; the fallback DIVI 2 / 487 is boot 2.*
2. The paced run's own counters (boot 3): **`drained` ≈ `produced` (both
   ≈ 2.1 M), `ring_dropped` = 0, `final_fill` within 2048 ± 512, `underruns`
   = 0**; `drops` OR `dups` steady — if the −1.0 % is real, `drops` ≈ 550/s
   × 38 s ≈ 21 k and `dups` ≈ 0; if the clock is nominal, `dups` ≈ 800 and
   `drops` ≈ 0. Either is a PASS; which one it is decides whether a
   fractional divider is worth a follow-up (recorded, not opened).
   *Boot 2: FAILED — drained 223,142 of 2.1 M (the cadence).*
3. The 3 s tone and the paced run's sound audibly free of periodic
   artefacts (Francesco's listening — a fidelity check, not a number).
   *Boots 3–9: crackles — traced boot by boot to delivery gaps (drop/dup
   clicks → the resampler; UART lines → removed; the flip's mailbox wait →
   the wait hook). Boot 10: PASSED — F clean by ear, `fifo_empty_drains`
   0, `max_drain_gap_us` 29; the control B crackles, 7 / 1,846.*
4. `throttled = 0x0`; the R0444 capacity/overhead/paced figures unchanged
   within ±1 (the change adds nothing to the governor's path).
Failure of 2 with 1 passing → the elastic controller's target/deadband is
re-examined (a D3 tuning, its own follow-up); failure of 1 → the fallback.

## Gate plan

- **Gate 0 (2026-09-09, complete):** `docs/research_gate0.md` (F-AR1…F-AR7).
- **Gate 1 (complete):** this document — no ADR; C-AO-R1 for ratification.
- **Gate 2:** main session — the arithmetic re-derived from the sources
  (F-AR1/F-AR2), the two annotations, the convention stated.
- **Gate 3 (complete):** the branch; cross build green; image
  `kernel8-r0447-audio.img` staged (size/sha in the state file).
- **Gate 4:** host verify (HAL syntax + host mocks); the target VERIFY above.
  - *Boots 1–7 (2026-09-09):* `tests/target/01…05-R0447_target.log` — DIVI 1
    dead → DIVI 2/487; the cadence (drain inside the throttle wait,
    `DRAIN_EVERY` 32); the resampler (no drop/dup); UART lines removed from
    the paced run (each was a crackle). Ring clean on every boot from 3 on;
    crackles persisted.
  - *Boot 8:* A (no flip) and B (flip) identical counters (`half_pairs` 0).
  - *Boot 9 (`kernel8-r0447i-audio.img`, `06-R0447_target.log`):*
    **C (the scale synthesised by the HAL, no model) CLEAN; A (model, paced,
    no flip) CLEAN; B (model, paced, with the flip) CRACKLES**, in the first
    notes of each scale. The model's own stream is exact on the host
    (221,680 taps of the scale guest: every value a sine value × 64, no index
    skip, run lengths 6–14 taps as the periods predict, right channel 0).
    So the gap is the core spinning inside the flip's mailbox round-trip
    for longer than the FIFO's 144 µs — the same mechanism as boot 2's
    cadence and boot 6's UART lines.
  - *Boot 10 (`kernel8-r0447k-audio.img`, `07-R0447_target.log`) — PASSED:*
    F clean by ear (`fifo_empty_drains` 0, `max_drain_gap_us` 29), B
    crackles (`fifo_empty_drains` 7, `max_drain_gap_us` 1,846): the flip's
    mailbox round-trip is the last blocking wait, and the hook closes it.
    GAPO reads set (0x30) on both F and B after the 1 s clear, so GAPO is not
    the discriminator; `fifo_empty_drains` is. The image had been built as
    the cure and its measurement: `am_fb_rpi4_set_wait_hook` runs the audio drain inside the
    mailbox spin loops (the driver knows nothing of audio); the instrument
    counts drains that found the FIFO already empty (`fifo_empty_drains`),
    the longest inter-drain interval (`max_drain_gap_us`) and GAPO after a
    1 s warm-up. Order: **F** = flip + hook (expected clean,
    `fifo_empty_drains` 0), then **B** = boot 9's flip (control, expected
    > 0). The scale first, per Francesco's instruction.
- **Gate 5 (2026-09-09):** shipped form = boot 10's F made permanent (the
  hook installed once after the audio init, so every mailbox wait in every
  stage feeds the FIFO; LISTEN reduced to one paced scale with the counters
  — the standing audio VERIFY of every image); merged to main `--no-ff`;
  ADR-0046 D5 and ADR-0052 D3 annotated in place with the shipped numbers;
  C-AO-R1 recorded in the state file's register, ratification Francesco's.
  Shipped image `kernel8-r0447-shipped.img` **526,296 bytes, sha256 `659d3471…`**
  (staged in `~/aminds-target-images/`; its first stage after bring-up is the
  scale).
  **Recorded for the follow-up, not opened here:** any core-blocking wait longer than 144 µs
  is an audio gap under polled delivery; the durable architecture is
  DMA (DREQ-paced) delivery from the ring to the PWM FIFO — its own ADR.
