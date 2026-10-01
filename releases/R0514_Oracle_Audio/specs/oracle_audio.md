# R0514 — the Perceptual Oracle, audio: rules and the tolerance's derivation

## Inputs

The exporter's output stream (`--audio`): s16le stereo at the tap rate, one
mixed sample per 64 colour clocks (3,546,895 / 64 = 55,420.2 Hz), cut into
fields by the Reference manifest's per-field sample counts (1,106 or 1,107).
Events: `A <field> <line>` — the compared machine's CPU writes to audio
registers, each positioned at its line.

## Rule 1 — exact, up to the one-line latency of CPU writes (§17.3, §17.8)

Every sample equal to the Reference's, except samples whose position in the
field falls on the line of a declared write or the next (the scanline
machine applies CPU register writes at the barrier, one line late, which is
deterministic and is the only admitted difference). A sample's line is
`index × lines / samples`. The Reference declares no events: against itself
it must be exact.

## Rule 2 — spectral, per field, within a derived tolerance

Per field: mono mix, Hann window, DFT, power folded into **1/12-octave
bands** from 100 Hz to 20 kHz (96 bands; 1/12 octave is the semitone, the
smallest interval music is written in, so a detuned channel cannot hide
inside a band); bands where both streams are under the floor are skipped,
a band under the floor on one side compares at the floor. **Tolerance 1.0
dB per band; floor −60 dBFS.**

**Derivation.** The Roadmap names two admissible bases. (a) *The board's
run-to-run resampling variation*: the elastic resampler's step alternates
by 5–21 units of 65,536 within a field (ADR-0058 §, from ADR-0056 A3.1's
35.5 units per ms), a rate deviation of at most 3.2 × 10⁻⁴ — 0.55 cents —
which moves at most 0.4 % of a band's width across its edge: under 0.02 dB
in any band. That basis is real and is below anything the comparison can
resolve; it bounds nothing useful. (b) *A psychoacoustic floor*: the just
noticeable difference of level for steady tones and broadband sound is
about 1 dB (0.5–1 dB in the best listening conditions; Zwicker & Fastl's
figure). **The tolerance is (b), 1.0 dB, stated as such**, with (a) shown
to lie two orders of magnitude inside it. The floor −60 dBFS is 20 dB
above the quietest step of an Amiga channel (8-bit sample × 6-bit volume,
≈ −84 dBFS): differences in bands nobody hears are not judged.

## What fails and what passes (the Roadmap's proof)

The Reference against a second export of itself: exact and 0 dB. The 1 %
slow build (`RX_FAULT=3`): exact fails everywhere; spectrally, a 3.5 kHz
partial moves 35 Hz, a 1/12-octave band there is 200 Hz wide, and the suite
measures 9.7 dB in the worst band — a detune is caught by the semitone
grid, as it would not be by 1/3-octave bands. A level change of 0.5 dB
passes the spectral rule and fails the exact one; 2 dB fails both.

## Residual, named

The exporter exposes the Reference's **mixed output** at the tap rate, not
the four channels' DMA sample streams; "the DMA sample stream compared
exactly" (§17.8) is therefore applied to the output stream. Exposing
per-channel streams needs a hook the frozen tree does not have; the
scanline machine will carry its own trace, and when it exists both
machines' channel streams can be compared from their traces. Carried as
O-AUDIO-DMA.
