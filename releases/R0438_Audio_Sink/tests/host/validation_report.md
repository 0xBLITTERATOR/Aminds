# R0438 — Gate 4 validation report (the HAL audio sink + Pi 4 audio)

**Verdict: PASS (host).** The HAL audio-sink boundary (ADR-0046) is
implemented; the host mock proves the model-side path; off-by-default
bit-identity holds. The Pi 4 PWM audio device is built in the cross
toolchain but NOT hardware-validated — the bring-up and its
rate/latency/drift measurement are Francesco's Bare-Metal Target
Validation (§34.5, D5), handed off.

## Independent verify (main session, re-run)

- **Host `verify`: 28,684 PASS / 0 FAIL.** Baseline before R0438 was
  28,636. Delta **+48** = 47 new `test_audio_sink` checks + 1 new
  `check_bus_discipline.sh` check (6). **28,684 − 48 = 28,636 — every
  prior check byte-identical** (the sink is NULL by default and
  `machine_state_equal` excludes the bus, so R0437's/ADR-0029's
  observables and all goldens are unchanged).
- **Cross build (`build-rpi4`): green** with the R0435 flags
  (`-O3 -mcpu=cortex-a72 -flto`); `kernel8.img` 507,736 bytes; boot-image
  `verify` green (entry, no FP/SIMD, no undefined symbols, LTO-inlined
  libc, R0375 guest hash). `am_machine_t` size assert 1,319,008 →
  1,319,016 (one pointer on `am_bus_t`), caught inside `verify`.

## Obligations (ADR-0046 D6) — disposition

1. **Host `verify` unchanged with no sink attached** — MET (28,636
   bit-identical).
2. **The mock receives the mixed stream matching the summed
   representation at the tap instants** — MET: `(left,right)` equals
   `am_chipset_audio_output` summed by the accessor's own `side[x]` map
   (C3), at the `cck % 64` cadence (consecutive taps exactly 64 CCK
   apart), including a two-channel same-side sum.
3. **The sink NULL by default, asserted** — MET (off-by-default identity
   proven at count and struct level).
4. **The Pi 4 audio device and Paula audible on hardware** — **MET /
   D5 CLOSED (2026-09-06):** Francesco confirmed a clean ~3 s tone on the
   3.5 mm jack. The bring-up took five boots and a deep investigation
   (`docs/deep_investigation_pi4_pwm_audio_routing.md`): boot-1 silence
   (the reset wiped the tone; no pacing); boot-2 paced but silent; boot-3
   the D5 diagnostics showed BERR set and the channel never transmitting;
   boot-4 the BERR fix (spaced PWM register writes) made PWM0 transmit at
   ~26.4 kHz but still silent; the investigation found the Pi 4 jack is on
   GPIO 40/41 = **PWM1** (0xFE20C800), not PWM0, with L/R swapped — boot-5
   with PWM1 + right-then-left produced the tone. The device
   (PWM1-to-3.5mm-jack, 54 MHz osc / div 2 / range 1024 ≈ 26.4 kHz, no
   config.txt needed) is validated on hardware.
5. **The audio-path cost/latency/drift measured** — PARTIAL (R3): the
   bring-up establishes the audio path works and drains at ~26.4 kHz with
   no drops/underruns during the paced run; a PROPER RTF-3 cost measurement
   (the audio tap+drain's charge against the machine's real-time budget,
   under the frozen R0375 timed method) is still OWED, together with the
   owed R0436 framebuffer-path cost — that timed-cost instrument is not yet
   built (an offered host-side next step).

## Tap, mix and guard — audited

The tap is a NULL-guarded STATELESS `timing->cck % 64 == 0` predicate in
`enter_one_cck`, gated on `AM_OK`, reading `am_chipset_audio_output` and
mixing by the published `side[x]` (0,3=L; 1,2=R) into int16 (sum range
−16384..+16256, no saturation). The discipline guard (check 6) enforces
`am_chipset_audio_output(` in `src/machine/*.c` only in `am_bus.c`,
excluding the defining TU `am_chipset.c` (C7). R0432's `aud_quiet` gate is
untouched (the tap only reads).

## Ratification conditions (R1–R3) — carried

R1 the underrun-hold is a Platform Output behaviour (a device/mock policy,
never machine state); R2 the SPSC ring + by-value interface leave a future
multicore lock-free queue without an interface change; R3 the audio-path
cost is recorded with the owed R0436 framebuffer cost for RTF-3.

## Deviations (rule 14, from `docs/gate3_implementation_notes.md`)

- A `%%` format literal printed through the `%s` CHECK macro; fixed.
- A two-channel check compared the accessor at a non-tap instant (passed
  by luck); replaced with a deterministic at-the-tap-instant check.
- A D6 wording residue ("the tap counter") contradicted C2's stateless
  tap; implemented stateless (C2 governs), struck from D6 at Gate 5.

## Authority boundary

No Bare-Metal Target Validation performed or simulated. The audible path
and its measurement are Francesco's; the device code builds cross only.
