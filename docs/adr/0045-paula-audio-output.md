# ADR-0045 — Paula's audio output: the DAC path (byte selection, volume, stereo sides)

- **Status:** **RATIFIED by Francesco in advance, 2026-09-05** ("emendo,
  procedi" / "ratifica, procedi") — the amendment discharges deferrals
  ADR-0029 had already pre-committed to the audio-output release, so
  Francesco authorised the ADR-0029 amendment ahead of the draft and
  instructed proceeding through the flow without a further ratification
  pause. A blind Opus Gate 2 review is run as a quality gate: **attempt 1
  (`releases/R0437_Audio_Output_Representation/docs/gate2_review_attempt1.md`)
  — FAIL, bounded remediation:** B-1, the DAC must multiply by the
  volcntrld-LATCHED volume (loaded at `pbufld1` once per word period), not
  the raw AUDxVOL — the faithful fix ADR-0029 deferred here, which also
  resolves the recompute-site error and the R0432 quiescence hazard; C1–C6
  applied (D2/D3/D6). **Attempt 2 pending** (B-1 changed the mechanism).
  The review trail and remediation move to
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
  stored-not-consumed bundle (`aud_outbuf` consumption, and `aud_vol`
  consumption via the **volcntrld** volume latch Figure 5-8 defers here)
  and **SRC-4** (stereo sides). ADR-0029's arcs, counters, interrupts, attach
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

### D2 — Volume: `out = signed_sample × latched_volume`, 0..64 (node00DC), via the volcntrld latch

AUDxVOL is a 6-bit register, values 64..0 — 65 levels — **linear in
amplitude** (node00DC Table 5-2: 64 = 0 dB, 32 = −6 dB, 16 = −12 dB, so
amplitude ∝ volume/64). **The DAC multiplies by the volcntrld-LATCHED
volume, not the raw register (Gate 2 attempt 1, B-1).** ADR-0029's
normative arc table places `volcntrld` on the two ENTRY arcs only —
`101→010` (DMA start) and `000→010` (direct mode) — NOT on the steady
`011→010` word load (the model's code agrees: the entry arcs carry
"volcntrld has no effect - no volume counter exists" markers, the
`011→010` arc does not). **OPEN — Gate 2 attempt 2, B-2 (blocks Gate 3):**
entry-arc-only `volcntrld` latches the volume ONCE at channel start, so a
mid-playback `AUDxVOL` change (the normal way Amiga music applies volume
envelopes) would never take effect until DMA restart — which contradicts
the known hardware behaviour. Whether the faithful model is (a) a live
register read at the DAC, (b) `volcntrld` on additional arcs (which would
amend ADR-0029's ratified arc table — Francesco's ratification), or (c)
some other latch cadence, is a Figure-5-8-image-plus-hardware question
routed to `gate-deep-investigation`; D2/D3's volume cadence is provisional
until it resolves. The value itself is `out = signed_byte × volume`
(0..64); only WHEN the volume is sampled is open. **Clamp ==
decode (No Magic §7.2):** `min(v & 0x7F, 64)` equals the documented bit-6
encoding `(v & 0x40) ? 64 : (v & 0x3F)` for every input, so Gate 3 may
implement either. At volume 64 the full ±128 sample spans the DAC's full
range; `out` ranges −128·64 = −8192 .. +127·64 = +8128 (signed 16-bit).
No saturation (the product cannot exceed int16); no filtering (node00EE,
later). The high byte being the first sample (D1) rests on the model's
established big-endian chip read (`am_memory_storage_read16`), making the
"high byte = first sample" chain explicit end to end.

### D3 — The output representation: a latched volume, a per-channel signed sample, and a read accessor

`am_chipset_t` gains two per-channel working fields: `aud_volcnt[4]` (the
volcntrld-latched volume, loaded from `aud_vol` at `pbufld1`'s volcntrld
arcs) and `aud_output[4]` (int16, D2's `signed_byte × aud_volcnt`).
`aud_output` is recomputed **inside `aud_tick` at exactly two arc
instants (C1)**: (i) `pbufld1` (`aud_pbufld1`, the 011→010 word load and
the 101→010 / 000→010 entries) — new word plus the volcntrld latch load →
high byte × latched volume; and (ii) the 010→011 `penhi` flip (the low
byte × latched volume). It is NOT recomputed on the AUDxVOL write path
(the earlier draft wrongly said `aud_vol` "changes inside the engine";
`aud_vol` changes only on the register write, and the DAC uses the LATCH,
not the register — so a write mid-word does not disturb the current
sample, and a **quiescent channel is never recomputed and holds its last
value, a faithful sample-and-hold**). No arc, counter, timing or
interrupt of ADR-0029 changes. A new accessor `am_chipset_audio_output()`
returns the four channels' current signed samples with their stereo sides
(D4) — the audio analogue of `am_chipset_display_line`. **Idle/disabled
channels (C6):** the accessor reports the **held last sample** (hardware
sample-and-hold), never a forced zero, so a later sink is not handed an
invented value.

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

**Files:** `src/machine/am_chipset.c` (the volcntrld latch load at
`pbufld1`, the `aud_output` recompute at the two arc instants of D3/C1,
the accessor), `include/aminds/am_chipset.h` (the `aud_volcnt[4]` and
`aud_output[4]` fields, the accessor and its output struct), the reset
path (**C2:** `aud_volcnt`/`aud_output` zero-initialised alongside
`aud_vol`/`aud_outbuf`, so a reset machine reports silence),
`docs/adr/0029-audio-dma.md` (annotated: the DAC bundle incl. volcntrld
and SRC-4 discharged), the release folder, `tests/machine/` (a new suite +
a golden of the output representation). **Blast radius (C5):** the two
added working fields are covered automatically by `machine_state_equal`'s
whole-struct memcmp (the header's memcmp-coverage comments,
`am_chipset.c:214-228`) — no determinism plumbing to add. **No change** to
any arc, counter, interrupt, attach path, or DMA. **Obligations:** (1) the
four audio suites and R0432's `aud_quiet` gate unchanged and green — every
ADR-0029 *observable* is byte-identical (the read-out is additive and
state-neutral); (2) **golden scope (C4):** cross-instance determinism
memcmps are unaffected (both instances compute the same new fields), while
any whole-struct golden legitimately changes once `aud_volcnt`/`aud_output`
are non-zero and is regenerated from the completed engine — `aud_output`
is by definition new state, not an ADR-0029 observable; (3) the volume
math checked at 0, 16, 32, 48, 64 against node00DC; (4) the stereo map
asserted (0,3=L; 1,2=R); (5) determinism; (6) a golden of `aud_output`
across a known waveform + volume reproduces byte-for-byte.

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
- **(E) Multiply by the RAW AUDxVOL register, read continuously.**
  Rejected (Gate 2 attempt 1, B-1): the hardware DAC multiplies by the
  volcntrld-LATCHED volume, loaded once per word period at `pbufld1`
  (Figure 5-8, deferred to this release by ADR-0029). Raw continuous read
  is a §7.3 Historical-Fidelity divergence, and it would also force a
  write-path recompute that touches quiescent channels (the R0432 B-1
  quiescence hazard); the latch (D3) is faithful AND avoids both.

## Consequences

- Paula's audio becomes a consumable representation; the next release's
  HAL audio sink + Pi 4 device make it audible (§34.7).
- ADR-0029's DAC-bundle and SRC-4 deferrals are discharged; the ADR-0008
  audio HAL trigger passes to the next release.
- No ADR-0029 *observable* changes: arcs, counters, interrupts and the
  four audio suites are byte-identical; the read-out is additive. Any
  whole-struct golden regenerates because `aud_volcnt`/`aud_output` are
  new state (C4), which is expected, not a regression.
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
