# R0447 — Audio rate match: the PWM drains at the model's tap rate

**Status:** **OPEN — boot 1 (DIVI 1 / range 974) FAILED criterion 1: drain
rate 38 pairs/s, the 54 MHz undivided PWM clock does not run on this board
(`tests/target/01-R0447_target.log`). The pre-declared fallback is built:
DIVI 2 / range 487 — 27 MHz, 55,441 pairs/s, 8.93 bits — image
`kernel8-r0447b-audio.img`, HANDED OFF as boot 2. C-AO-R1 is now the 487-level
convention, Francesco's to ratify with the release.** Opened 2026-09-09 from R0444's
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

## The convention (Francesco's to ratify) — C-AO-R1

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

## Acceptance (target, pre-declared)

1. `[R0447] drain rate over the ~3 s` reads **55,441 ± 1 %**. *Boot 1
   (DIVI 1 / 974): 38 pairs/s — FAILED; the fallback DIVI 2 / 487 is boot 2.*
2. The paced run's own counters: **`ring_dropped` = 0, `final_fill` within
   2048 ± 256, `underruns` = 0**, `dups` ≈ 21/s × 38 s ≈ 800 ± 50 %,
   `drops` ≈ 0.
3. The 3 s tone and the paced run's sound audibly free of periodic
   artefacts (Francesco's listening — a fidelity check, not a number).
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
- **Gate 5:** merge after the target confirms 1–4; annotations; the
  convention recorded in the state file's register.
