# R0437 (Platform Output — Paula's audio output representation) — Gate 0 research record

**Status:** IN PROGRESS 2026-09-05. **Protocol:**
`docs/guides/GATE0_RESEARCH_PROTOCOL.md`. **Milestone:** Platform Output
(Roadmap v1.4, "make the reconstructed machine seen and heard"). R0436
built the *seen* half (the display framebuffer); this release begins the
*heard* half. **Model in force:** the session model; no project pin.

**Why this release, and why now.** ADR-0029 (Audio DMA, R0413) built
Paula's four audio state machines (Figure 5-8, one per channel, clocked
at CCK) but deliberately stopped at the DAC: it records
`aud_outbuf`/`aud_vol` as **"STORED AND NOT CONSUMED"** and names, in its
own freeze rows, *"the DAC stored-not-consumed bundle (aud_outbuf/aud_vol
consumption) ... owner: that [audio-output] release"* and *"SRC-4 (stereo
sides) ... owner: that release,"* adding that the audio-output release
*"inherits SRC-4 and the ADR-0008 HAL trigger together"* (ADR-0029,
Future Implications and freeze rows). This is that release. It is the
audio analogue of Denise producing the Display Representation across
R0427–R0431: it completes the machine-side **audio output
representation** — the consumable per-channel output sample — which a
later release's HAL audio sink and Pi 4 audio device will consume, on the
ADR-0044 display-sink pattern.

## Scope researched

The deferred DAC path inside `aud_tick` (`src/machine/am_chipset.c`): how
the loaded output word (`aud_outbuf`, from `pbufld1`) and the `penhi`
byte-selection flag (already tracked in the 010/011 states — 010 self
`[penhi]` = high byte, 011 self `[/penhi]` = low byte) combine with the
6-bit volume (`aud_vol`, the 65-level 0–64 encoding, ADR-0029 D-item) to
produce the per-channel signed output sample; and the fixed Amiga stereo
assignment (SRC-4). What this release must and must NOT decide —
specifically, that no HAL audio boundary and no Pi 4 audio device are
built here (that is the next release, the audio counterpart to R0436),
and that the two-physical-clocks audio pacing / elastic-audio question
(Exec §4.4, `ANNEX_Reactivity_Mechanisms.md` §A.3) is untouched.

## Sources, two families (Gate 0 protocol)

- **Primary — the Authorized Technical Ground Truth (§4.3.1):** the
  Amiga Hardware Reference Manual, Chapter 5 (Audio), **Figure 5-8** (the
  audio state machine ADR-0029 already transcribed) and the chapter's DAC
  description — the 8-bit signed two's-complement sample, the 6-bit
  volume register (0–64, where 64 is full and the range is 65 levels),
  the high-byte-then-low-byte output order (`penhi`), and the sample rate
  = colour-clock / period. **These exact facts (volume attenuation
  arithmetic, sample signedness, byte order, the 64 = unity level) are to
  be swept from the AHRM corpus and cited per node before Gate 0 closes**
  — provisional values here are the well-established Amiga semantics,
  marked for primary-source confirmation (No Fabricated Knowledge, §6.4).
  Stereo sides (SRC-4): channels 0 and 3 to one output, 1 and 2 to the
  other — to be confirmed against the AHRM/hardware.
- **Secondary — the ratified model and its ADRs (Existing
  Implementation, lowest authority §11.1):** ADR-0029 (the audio DMA ADR
  and its deferral rows), the model's ratified per-channel arcs and the
  `penhi`/`aud_outbuf`/`aud_vol` fields (`am_chipset.h`, `am_chipset.c`),
  R0413's Gate records. These fix the state-machine context the DAC path
  attaches to; they are not authority over the DAC semantics themselves.

## Findings (provisional — AHRM sweep pending)

### F-AO1 — The output representation is what R0437 adds; the state machine already exists

`aud_tick` already runs Figure 5-8 and tracks `penhi` (010 = high byte,
011 = low byte) and loads `aud_outbuf` at `pbufld1`; the code marks
exactly where the DAC would act ("THERE IS NO DAC. volcntrld and penhi
have no effect here"). R0437 adds the missing step: select the byte
`penhi` names from the output word, apply the 6-bit volume, and store the
result as the channel's current signed output sample — a new
machine-readable field (the audio counterpart to `am_chipset_display_line`'s
per-line buffer). No arc, no timing, no counter changes.

### F-AO2 — Volume application and signedness are AHRM facts, not model choices (§6.4)

The output sample is 8-bit signed two's complement; the 6-bit volume
(0–64) scales it. The exact arithmetic (sample × volume, and whether/how
it saturates or shifts to the DAC's range) is an AHRM fact to cite per
node, not to invent. **VERIFY at Gate 0 close / Gate 1:** the volume
scaling formula and range, from AHRM Chapter 5.

### F-AO3 — Stereo sides (SRC-4) are fixed hardware assignment

The Amiga routes channels 0 and 3 to one stereo side and 1 and 2 to the
other. This release records that assignment as part of the output
representation so a later mixing/sink release does not re-decide it
(ADR-0029: "the audio-output release must not re-decide" the latched DAC
inputs). **VERIFY:** the exact left/right mapping against the AHRM.

### F-AO4 — What this release must NOT do

No HAL audio boundary, no Pi 4 audio device (PWM/analog jack, I2S, or
HDMI audio) — that is the next Platform Output release, the audio
counterpart to R0436's framebuffer, and it is where the ADR-0008 audio
HAL trigger (ADR-0029) actually fires. No audio pacing / elastic-audio /
two-clocks decision (Exec §4.4, §A.3). No change to the arcs, counters,
interrupts, attach delivery, or DMA of ADR-0029.

## Dependency analysis — model policy

R0437 completes a deferred piece of an already-ratified engine (Paula's
DAC output), touching `src/machine/am_chipset.c` audio only; it adds a
machine output field and its computation, no new engine and no CPU state,
but the DAC semantics are genuinely new mechanism grounded in the AHRM
and it amends ADR-0029. Per the Gate Model Policy this is an escalation
candidate (new mechanism) → **Opus for Gates 2 and 3**, with the Gate 0
AHRM sweep completed first.

## What the ADR must decide (Gate 1, amending ADR-0029)

D1 the byte selection (penhi → high/low byte of the output word); D2 the
volume application (the AHRM formula and range); D3 the signed
output-sample representation and the new machine-readable field(s) that
hold it; D4 the stereo-side assignment (SRC-4); D5 that no HAL boundary,
no device, and no pacing are decided here; D6 bounds (the ADR-0029 arcs,
counters and interrupts untouched; determinism; a golden from the
unmodified-plus-DAC engine).

## The decision that is Francesco's (surfaced now)

Amending ADR-0029 to discharge its DAC-bundle and SRC-4 deferrals is a
ratification (Manifest §6.3). The ADR is drafted, blind-reviewed at Gate
2, and brought to Francesco to ratify before implementation — the one
hard stop.
