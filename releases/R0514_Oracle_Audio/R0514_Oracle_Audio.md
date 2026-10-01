# R0514 — the Perceptual Oracle, audio

**OPENED 2026-10-01**, the second release of the Perceptual Oracle
milestone: the audio half of §17.8's instrument, with its tolerance
derived and written down, proved against the detuned build. A host tool;
no machine change; the Reference untouched.

## Gate 0

Two rules (`specs/oracle_audio.md`): exact up to the one-line latency of
declared CPU writes, and spectral per field in 1/12-octave bands within
1.0 dB — the psychoacoustic basis, with the board's measured resampling
variation shown to lie two orders of magnitude inside it. The Roadmap's
"not from a number that makes a test pass" is met by stating the basis
first and measuring the broken build against it after: the 1 % detune
lands at 9.7 dB.

## Gate 1 — specification

`specs/oracle_audio.md`; suite `tests/host/test_oracle_audio.c` T1–T6
(self; one sample without and with an event; the 1 % detune; −0.5 dB and
−2 dB against the tolerance; the bands' placement): **8 checks, 0 failures.**

## Gate 3 — implementation

`tools/oracle/oracle_audio.c` (`ao_band_spectrum`, `ao_audio_run`),
`oracle audio --ref --new --manifest [--events] [--tol-db] [--floor-dbfs]
[--no-spectral] [--fields]`; CMake: `oracle_core` gains the file and `m`,
`test_oracle_audio` in `verify`.

## Gate 4 — host (`docs/evidence/audio_verdicts.txt`)

2,600 fields of *State of the Art*, the Reference library:

| compared against the Reference | verdict |
|---|---|
| the Reference, a second export | **PASS** — exact, worst band 0.00 dB |
| `RX_FAULT=3`, the stream 1 % slow | **FAIL** — the demo is silent until field ≈ 1460; of the 1,140 fields with sound every one fails exact (1,250,176 samples rejected) and 1,067 fail spectral, worst band 38.0 dB at 200 Hz |
| `RX_FAULT=1`, palette shift | PASS — audio untouched, as it must be |

## Gate 5 — FROZEN 2026-10-01

§32.1: T1–T6 green (8/0), the detuned build failed, the Reference exact against itself; §32.2: a tool, no machine change; §32.3: host `verify` **rc 0, 29,718 `[PASS]`, 0 `[FAIL]`** (`logs/r0514_verify.log`); §32.4: this document, the spec, the verdicts. Residual O-AUDIO-DMA carried in the milestone register.
