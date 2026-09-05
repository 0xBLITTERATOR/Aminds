# R0437 — Gate 4 validation report (Paula's audio output representation)

**Verdict: PASS (host).** ADR-0045's DAC read-out is implemented; the new
suite proves the output representation; every ADR-0029 audio observable is
byte-identical. No HAL boundary and no Pi 4 audio device exist yet (D5),
so there is no bare-metal step for this release.

## Independent verify (main session, re-run)

- **Host `verify`: 28,636 PASS / 0 FAIL.** Baseline before R0437 was
  28,608 / 0. Delta **+28**, exactly the new `test_audio_output` suite's
  checks. The two existing audio executables (`test_audio_dma`,
  `test_audio_quiescence`), all 57 audio-state goldens, and R0432's
  `aud_quiet` gate are unchanged and green — the byte store is additive
  and state-neutral to every ADR-0029 observable.

## Obligations (ADR-0045 D6) — disposition

1. **Four audio suites + `aud_quiet` unchanged and green** — MET.
2. **Golden scope** — MET: cross-instance determinism memcmps unaffected;
   the new 3000-record output-representation golden
   (`tests/machine/frozen/audio_output_sineramp.golden`) regenerates
   byte-identically from the completed engine.
3. **Volume math at 0/16/32/48/64** — MET, with positive and negative
   bytes and the `min(v & 0x7F, 64) == node0017 bit-6 decode` identity,
   range −8192..+8128.
4. **Stereo map (0,3=L; 1,2=R)** — MET (asserted against node00D9 as
   adjudicated by §7.3).
5. **Determinism** — MET (whole-chipset memcmp covers `aud_outsample`).
6. **Live-read witness** — MET: a mid-playback `AUDxVOL` write is seen by
   the accessor immediately (half amplitude at volume 32, silence at 0)
   with `aud_state`/`aud_ptr`/`aud_outbuf`/`aud_outsample` unchanged — i.e.
   no DMA restart, the faithful volume-envelope behaviour the deep
   investigation established.

## Byte selection & C7 — audited

`aud_pbufld1` stores the high byte of the freshly loaded `aud_outbuf`
(state 010 will output it), selected explicitly from `aud_outbuf` (not by
reading `aud_state`, which is the pre-arc value there); the 010→011 flip
stores the low byte. High-byte-first matches node00DA and the model's
big-endian chip read (D1).

## Deviations (rule 14, from `docs/gate3_implementation_notes.md`)

- A CMake `verify`-chain echo containing an apostrophe ("Paula's") was fed
  to `/bin/sh` by `-E echo` as an unterminated quote and aborted `verify`
  before the suite ran; reworded. No behavioural effect.
- Three unused locals removed from the first suite draft before the first
  successful build.

## Authority boundary

No Bare-Metal Target Validation performed or simulated (Francesco's
alone). The audible path does not exist yet: R0437 builds no HAL boundary
and no Pi 4 audio device (D5). The next Platform Output release adds the
HAL audio sink (the ADR-0044 pattern) and the Pi 4 audio device.
