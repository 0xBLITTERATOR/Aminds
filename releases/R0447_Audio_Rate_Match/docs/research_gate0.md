# R0447 — Gate 0 research record: the PWM rate matched to the audio tap

**Source.** R0444's target boot (2026-09-09, `releases/R0444_Pacing_Governor/
tests/target/01-R0444_target.log`, read in `docs/gate5_reading.md`): the
Real-Time Governor holds real time (paced 1.00×) but the audio ring ends the
paced run FULL (`final_fill = 4095`). This record establishes why, from the
board's own numbers and the driver's own constants, and what R0447 changes.
Two-family discipline: (1) completeness — every rate in the chain, sourced;
(2) weighting — the board's measurement and the datasheet-derived driver
constants over any ADR's assumption.

## Findings

- **F-AR1 — The production rate is fixed by the model and is 55,420.2
  pairs/s at real time.** ADR-0046 D2: the bus publishes one mixed stereo
  sample every K = 64 colour clocks (`am_bus.c`, `timing->cck % 64 == 0`);
  the PAL colour clock is 3,546,895 Hz (`am_timing.h`); 3,546,895 / 64 =
  55,420.23. Under R0444's governor the model runs at 1.00× real time, so
  this IS the paced production rate.
- **F-AR2 — The drain rate is fixed by the PWM configuration and is 26,367
  pairs/s.** `am_audio_rpi4.c`: clock source the 54 MHz oscillator (confirmed
  by R0438 boots 3/4, the driver's own comment), `CM_PWMDIV` DIVI = 2 →
  27 MHz PWM clock; `PWM_RANGE` 1024 ticks per output sample → 26,367
  periods/s per channel; both channels share the FIFO, the drain writes one
  word per channel per ring sample (`am_audio_rpi4_drain`: `right` then
  `left`), and `drained` counts ring samples = stereo pairs. So the device
  consumes **26,367 pairs/s**.
- **F-AR3 — The mismatch is 2.10×, not "~5 %".** ADR-0052 D3 wrote: "R0438
  bring-up: `produced=82422 drained=78328 underruns=0 dropped=0` — stable,
  ~5 % rate mismatch". That run was paced TO THE PWM (production stops when
  the ring is full — D3's own M2 caveat), so produced − drained = 4,094 =
  **the ring's capacity (4096 − 1 − 1)**, not a rate difference; and
  drained / ~3 s ≈ 26.1 k/s IS the drain rate of F-AR2. R0444's capture
  repeats it exactly: 82,397 − 78,303 = 4,094. The elastic controller was
  therefore sized (one sample per field, ADR-0052 D3) against a premise
  ~40× too small: 55,420 − 26,367 = 29,053 pairs/s ≈ 581 per field, against
  a correction of 1 per field. **Consequence in R0444's paced run:** the
  ring saturates within ~0.14 s and the ring's own drop-on-overrun
  (`dropped`, not printed by the pacing stage) discards ~52 % of the
  samples for the rest of the run — a crude decimation, time-correct but
  unfiltered. Pacing itself is unaffected (paced 1.00×).
- **F-AR4 — The remedy is the DAC clock, and it was already the VERIFY
  owed.** ADR-0046 D3 deferred "elastic audio and the DAC-clock governor";
  ADR-0052 took the elastic half. ADR-0046 D5 / the driver's own header:
  "the exact range and the divisor that pairs with it to hit the wanted
  sample rate are the central D5 VERIFY: this default is the documented Pi
  analogue-audio choice, not a measured one." The wanted rate is F-AR1's.
  Options, from the 54 MHz source:
  - **(a) DIVI 1, range 974:** 54,000,000 / 974 = **55,441.5 pairs/s
    (+0.038 %)**, 974 levels = 9.93 bits. **Chosen.**
  - (b) DIVI 2, range 487: the same rate at 8.93 bits — the fallback if the
    board refuses DIVI 1 (the clock manager's MASH-0 integer divide should
    accept 1; the 54 MHz PWM clock is within the peripheral's range — the
    board decides, D5 VERIFY).
  - (c) a PLL source with a fractional divider: exact rate, but the Pi 4's
    PLL frequencies are not yet confirmed on this board and MASH adds
    jitter; not needed for a +0.038 % residual.
  - (d) change K from 64 to 128 (27,710 pairs/s): a MODEL convention change
    (ADR-0046 D2; 64 < 124, Paula's fastest period) — rejected, the output
    would fall below Paula's own maximum rate.
- **F-AR5 — After the match, ADR-0052 D3's controller is adequately sized.**
  Residual +0.038 % = the PWM 21 pairs/s faster than production → the ring
  drains toward empty by 0.42 samples per field; the controller's
  one-duplicate-per-field (out of measurement mode) more than covers it and
  the deadband (±256 around 2048) keeps it quiet in between. Expected
  steady state: `final_fill` ≈ 2048, `ring_dropped` = 0, `dups` ≈ 21/s,
  `drops` ≈ 0, `underruns` = 0. Oscillator tolerance (±50 ppm class) is two
  orders below the residual.
- **F-AR6 — Resolution is a Platform Output convention change, recorded.**
  10.0 → 9.93 bits per channel (1024 → 974 levels). Paula's samples are
  8-bit × 6-bit volume; the PWM carrier moves from 26.4 kHz to 55.4 kHz
  (further above audibility). Named **C-AO-R1** in the release document,
  for Francesco's ratification with the release (his standing rule for
  Platform Output presentation choices).
- **F-AR7 — What the capture could not tell, and what R0447's instrument
  adds.** R0444's `elastic: drops=3806` accumulated over three runs (counters
  reset only at init). R0447 zeroes the counters before the paced run and
  prints the paced run's own `drops / dups / ring_dropped / produced /
  drained / final_fill / underruns`; the R0438 stage prints the measured
  drain rate (`drained / 3 s`) so F-AR2's number is read directly on the
  board.

## Dependency analysis / model policy

HAL only (`src/hal/rpi4/am_audio_rpi4.[ch]`, `main.c`'s two stages); no model
change, no ADR: it completes ADR-0046 D5's pre-declared VERIFY with the
measured target and corrects ADR-0052 D3's premise by annotation. Gate 2 on
the main session (no new architecture; a Platform Output convention to
ratify); Gates 3–4 on the main session. **Target VERIFY (Francesco):** the
R0438 stage's drain rate ≈ 55,441 pairs/s; the paced run's `ring_dropped`
≈ 0 and `final_fill` near 2048; the 3 s tone and the paced run's audio
audibly clean (his listening); `throttled = 0x0`.
