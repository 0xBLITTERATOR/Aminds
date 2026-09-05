# ADR-0045 — Paula's audio output: the DAC path (byte selection, volume, stereo sides)

- **Status:** **RATIFIED by Francesco in advance, 2026-09-05** ("emendo,
  procedi" / "ratifica, procedi") — the amendment discharges deferrals
  ADR-0029 had already pre-committed to the audio-output release, so
  Francesco authorised the ADR-0029 amendment ahead of the draft and
  instructed proceeding through the flow without a further ratification
  pause. A blind Opus Gate 2 review is still run as a quality gate; its
  trail and any remediation move to
  `releases/R0437_Audio_Output_Representation/docs/adr_history.md` at Gate
  5 (the ratified-ADR-text discipline). **Model, read from the settings
  files:** project `.claude/settings.json` — `permissions` only; user
  file — `"model": "opus"` (Gate 0 escalates Gates 2 and 3 to Opus, a new
  mechanism).
- **Date:** 2026-09-05.
- **Release:** R0437 (Platform Output — Paula's audio output
  representation). Gate 0 record:
  `releases/R0437_Audio_Output_Representation/docs/research_gate0.md` —
  F-AO1–F-AO4.
- **Amends:** **ADR-0029 (Audio DMA)** in place — discharges its two
  deferral rows owned by "the audio-output release": the DAC
  stored-not-consumed bundle (`aud_outbuf`/`aud_vol` consumption) and
  **SRC-4** (stereo sides). ADR-0029's arcs, counters, interrupts, attach
  delivery and DMA are untouched; only the deferred DAC read-out is added.
- **Ground truth:** Amiga Hardware Reference Manual, Chapter 5, fetched
  `curl -k` from `amigadev.elowar.com/read/ADCD_2.1/Hardware_Manual_guide/`:
  node00DA (sample format), node00DC (volume), node00D7 (the 8-bit DAC),
  node00D9 (stereo sides, with the disclosed web-vs-printed conflict).
  Emu68/WinUAE not consulted.

## Context

ADR-0029 built Paula's four audio state machines (Figure 5-8) but stopped
at the DAC: it loads `aud_outbuf` from the holding latch and tracks
`penhi` (the high/low byte selector) yet computes no output sample,
marking the read-out "STORED AND NOT CONSUMED ... the audio-output
release's." Paula's audio is modelled and inaudible. This release
completes the machine-side **audio output representation** — the per-channel
signed, volume-scaled sample and its stereo side — the audio analogue of
the Display Representation Denise produces. It builds no HAL boundary and
no Pi 4 audio device; that is the next Platform Output release, on the
ADR-0044 display-sink pattern, and it is where the ADR-0008 audio HAL
trigger fires.

## Decisions

### D1 — Byte selection: `penhi` picks the high byte first, then the low byte

A data word holds two 8-bit samples; the hardware outputs the **high byte
first, then the low byte** (node00DA: "stored in byte address order, first
sample at the lowest byte address"; the 68000 is big-endian). This is
exactly the model's existing `penhi` (state 010 self = high byte, 011 self
= low byte). The current output byte is
`penhi ? (aud_outbuf >> 8) : (aud_outbuf & 0xFF)`, interpreted as an
**8-bit signed** value (−128..+127, node00DA/node00D7's eight-bit DAC).

### D2 — Volume: `out = signed_sample × volume`, volume 0..64 (node00DC)

AUDxVOL is a 6-bit register, values 64..0 — 65 levels — **linear in
amplitude** (node00DC Table 5-2: 64 = 0 dB, 32 = −6 dB, 16 = −12 dB, so
amplitude ∝ volume/64). The faithful integer output sample is therefore
`out = signed_byte × volume`, with volume clamped to 0..64 (the model
already stores the 65-level encoding, ADR-0029). At volume 64 the full
±128 sample spans the DAC's full range; `out` therefore ranges
−128·64 = −8192 .. +127·64 = +8128 (a signed 16-bit value). No
saturation is applied (the product cannot exceed int16), and no filtering
(the low-pass "LED" filter, node00EE, is a later concern, not this
representation).

### D3 — The output representation: a per-channel signed sample + a read accessor

`am_chipset_t` gains a per-channel current output value
`aud_output[4]` (int16: D2's `signed_byte × volume`), recomputed where
`penhi`, `aud_outbuf` or `aud_vol` change — inside the existing audio
engine, adding no arc, no counter, no timing and no interrupt. A new
accessor `am_chipset_audio_output()` returns the four channels' current
signed samples together with their stereo sides (D4) — the audio analogue
of `am_chipset_display_line`. It is a pure read of model state; the DAC
read-out is state-neutral to every ADR-0029 observable.

### D4 — Stereo sides (SRC-4): channels 0 and 3 → LEFT, 1 and 2 → RIGHT

node00D9 carries a primary-source conflict: the **web** AHRM says 1,2 =
left / 0,3 = right, but its own footnote records the **printed manual (HRM
1e, 6th print, 1988, p.136) and the real hardware** as **0,3 = left / 1,2
= right**. By Historical Fidelity (§7.3 priority 1 — the real machine's
behaviour wins over a documentation variant), SRC-4 = **0,3 LEFT, 1,2
RIGHT**; the web R-L-L-R is a recorded web-edition error. The accessor
reports the side per channel as a fixed map; a later mixing/sink release
consumes it and MUST NOT re-decide it (ADR-0029).

### D5 — What this release does NOT decide

No HAL audio boundary and no Pi 4 audio device (PWM/analog jack, I2S, or
HDMI audio) — the next Platform Output release, where the ADR-0008 audio
HAL trigger fires. No mixing/summing of the two channels on a side (the
representation exposes the four channel samples; summing is the sink
release's). No audio pacing, elastic audio, or two-physical-clocks
decision (Exec §4.4, `ANNEX_Reactivity_Mechanisms.md` §A.3). No filtering
(node00EE). No change to ADR-0029's arcs, counters, interrupts, attach
delivery or DMA.

### D6 — Gate 3 bounds and Gate 4 obligations

**Files:** `src/machine/am_chipset.c` (the DAC read-out inside the audio
engine, the `aud_output` recompute, the accessor), `include/aminds/am_chipset.h`
(the `aud_output[4]` field, the accessor and its output struct, `penhi`/
volume references), `docs/adr/0029-audio-dma.md` (annotated: the DAC
bundle and SRC-4 discharged), the release folder, `tests/machine/` (a new
suite + a golden of the output representation from the completed engine).
**No change** to any arc, counter, interrupt, attach path, or DMA; the
existing audio suites and their goldens stay byte-identical (the read-out
is additive and state-neutral). **Obligations:** (1) the four audio
suites and R0432's `aud_quiet` gate unchanged and green; (2) a golden of
`aud_output` across a known waveform+volume reproduces byte-for-byte from
the completed engine; (3) the volume math checked at the boundary values
(0, 16, 32, 48, 64) against node00DC; (4) the stereo map asserted
(0,3=L; 1,2=R); (5) determinism.

## Alternatives considered and rejected

- **(A) Pre-mix into two stereo values (left = ch0+ch3, right = ch1+ch2)
  here.** Rejected: mixing is the sink/output release's, and summing
  before the sink forecloses per-channel effects and the elastic-audio
  decision; the representation stays per-channel (as the Display
  Representation stays per-line, not pre-composited).
- **(B) Store only the raw selected byte and the volume, deferring the
  multiply to the sink.** Rejected: ADR-0029 assigns `aud_vol`
  *consumption* to this release; the multiply is a faithful DAC step
  (node00DC), not a presentation choice, so it belongs in the model.
- **(C) Follow the web AHRM's stereo sides (1,2 = left).** Rejected:
  §7.3 — the printed manual and real hardware (0,3 = left) win; the web
  text is a known error, disclosed.
- **(D) Apply the low-pass filter / saturation now.** Rejected: the
  filter (node00EE) is a later concern and `signed_byte × volume` cannot
  overflow int16, so no saturation is needed.

## Consequences

- Paula's audio becomes a consumable representation; the next release's
  HAL audio sink + Pi 4 device make it audible (§34.7).
- ADR-0029's DAC-bundle and SRC-4 deferrals are discharged; the ADR-0008
  audio HAL trigger passes to the next release.
- No ADR-0029 observable changes: arcs, counters, interrupts and the four
  audio goldens are byte-identical; the read-out is additive.
- The stereo-side conflict is resolved once, on the side of real
  hardware, and recorded.

## Future implications

- The next Platform Output release adds the HAL audio sink (the ADR-0044
  pattern for audio) and the Pi 4 audio device, consuming this
  representation and firing the ADR-0008 audio trigger; it decides mixing
  and, with the pacing release, the audio DAC clock (Exec §4.4) and
  elastic audio (§A.3).
- The low-pass "LED" filter (node00EE) and the direct (non-DMA) output
  path (node00EF) remain later concerns.
