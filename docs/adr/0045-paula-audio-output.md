# ADR-0045 — Paula's audio output: the DAC path (byte selection, volume, stereo sides)

- **Status:** **RATIFIED by Francesco, 2026-09-05** ("emendo, procedi" /  **Amended by ADR-0067 (R0519, ratified 2026-10-03)** in the clauses that carry its inline note.
  "ratifica, procedi"); **Amendment A1 (R0498) RATIFIED by Francesco 2026-09-24 — the audio output's low-pass filter (node00ED, node00EE), ALWAYS IN CIRCUIT: the reference machine is an early A500 with no bypass bit (A1.D3); its order is convention C-AU2, his ear's; see the end of this document.** **FROZEN (Gate 5) 2026-09-05** with R0437. Three
  blind Opus Gate 2 reviews (attempts 1–2 FAIL→remediated, attempt 3 PASS
  WITH CONDITIONS) and a Fable deep investigation of the volume cadence are
  recorded in `releases/R0437_Audio_Output_Representation/docs/adr_history.md`.
  Release document:
  `releases/R0437_Audio_Output_Representation/R0437_Audio_Output_Representation.md`.
- **Date:** 2026-09-05.
- **Release:** R0437 (Platform Output — Paula's audio output
  representation). Gate 0 record:
  `releases/R0437_Audio_Output_Representation/docs/research_gate0.md` —
  F-AO1–F-AO4.
- **Amends:** **ADR-0029 (Audio DMA)** in place — discharges its two
  deferral rows owned by "the audio-output release": the DAC
  stored-not-consumed bundle (`aud_outbuf` consumption, and `aud_vol`
  consumption via a **live register read** at the DAC — the deep
  investigation found `volcntrld` is a counter phase-reset, not a value
  latch, so ADR-0029's arc table is correct and **unchanged**) and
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

### D2 — Volume: `out = signed_sample × live AUDxVOL` (0..64, node00DC) — the volume is read live

AUDxVOL is a 6-bit register, values 64..0 — 65 levels — **linear in
amplitude** (node00DC Table 5-2: 64 = 0 dB, 32 = −6 dB, 16 = −12 dB, so
amplitude ∝ volume/64). **The DAC reads the volume LIVE, not a latch**
(`deep_investigation_volume_cadence.md`): `volcntrld` reloads the volume
**counter** — a 64-slot raster
phase reset — **not** the volume value; AUDxVOL is a ones/zeros duty
pattern read live every 64-colour-clock raster cycle (AHRM node0017: bit 6
"64 ones, no zeros", bits 5-0 "111111 = 63 1s, one 0"), and node00F2's
glossary distinguishes the volume **latch** (the AUDxVOL back-up) from the
**counter** (`volcntrld`'s target). So a mid-playback `AUDxVOL` write
takes effect within ≤ 64 CCK, no DMA restart — which is exactly the Amiga
volume-envelope behaviour (node00E7 attach-mode tremolo changes the
modulated channel's volume mid-playback with no arc of its own firing;
RKM Devices node0035 `ADCMD_PERVOL` changes volume "in progress ...
immediately"). **This is why ADR-0029's arc table is CORRECT as ratified**
(`volcntrld` on the entry arcs only) and needs no amendment: it is a
counter phase-reset, not a value latch. The faithful output sample is
therefore `out = signed_byte × AUDxVOL` with the volume read live (D3),
clamped to 0..64. **Clamp ==
decode (No Magic §7.2):** `min(v & 0x7F, 64)` equals the documented bit-6
encoding `(v & 0x40) ? 64 : (v & 0x3F)` for every input, so Gate 3 may
implement either. At volume 64 the full ±128 sample spans the DAC's full
range; `out` ranges −128·64 = −8192 .. +127·64 = +8128 (signed 16-bit).
No saturation (the product cannot exceed int16); no filtering (node00EE,
later). The high byte being the first sample (D1) rests on the model's
established big-endian chip read (`am_memory_storage_read16`), making the
"high byte = first sample" chain explicit end to end.

### D3 — The output representation: a per-channel selected byte + a live-volume accessor

> **[Amendment by ADR-0067 (R0519), RATIFIED by Francesco 2026-10-03.]** For the new machine the accessor `am_chipset_audio_output()` is retired (it remains in `reference/`); the TAP entry's function in `am_paula.c` applies the same expressions to the recorded raw volume, the live value at the tap clock (ADR-0067 D1).

`am_chipset_t` gains one per-channel working field: `aud_outsample[4]`
(int8, the `penhi`-selected signed sample byte). It is stored **inside
`aud_tick` at exactly two arc instants**: (i) at `pbufld1` a new
word has just been loaded into `aud_outbuf` and state 010 (`penhi`) will
output its **high** byte, so store `(int8)(aud_outbuf >> 8)`; (ii) at the
010→011 `penhi` flip, state 011 outputs the **low** byte, so store
`(int8)(aud_outbuf & 0xFF)`. **The byte is selected explicitly from
`aud_outbuf` per instant, not by reading `aud_state` mid-arc**
(`aud_pbufld1` runs before the state field is updated and is shared across
arcs, so the store is gated to the specific arc). No arc, counter, timing
or interrupt of ADR-0029 changes; `volcntrld` remains the counter
phase-reset it already is (no value latch added — D2). A new accessor
`am_chipset_audio_output()` returns, per channel, `aud_outsample ×
clamp(aud_vol, 0..64)` computed **with the volume read LIVE at call time**
(so volume envelopes track within ≤ 64 CCK, D2), together with the stereo
sides (D4) — the audio analogue of `am_chipset_display_line`.
**Idle/disabled channels:** `aud_outsample` holds its last stored
byte (waveform sample-and-hold — a quiescent channel is never re-stored,
so R0432's `aud_quiet` gate is untouched); the accessor still multiplies
by the live volume and never forces zero, so a later sink is not handed an
invented value. (Whether an off channel's DAC should gate to silence is a
disclosed residual for the later audible-output release, not decided
here.)

### D4 — Stereo sides (SRC-4): channels 0 and 3 → LEFT, 1 and 2 → RIGHT

> **[Amendment by ADR-0067 (R0519), RATIFIED by Francesco 2026-10-03.]** The side map moves into `am_paula.c`, unchanged (ADR-0067 D1).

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

**Files:** `src/machine/am_chipset.c` (the `aud_outsample` byte store at
the two arc instants of D3 — high byte at `aud_pbufld1`, low byte at the
010→011 flip — and the live-volume accessor), `include/aminds/am_chipset.h`
(the single `aud_outsample[4]` int8 field, the accessor and its output
struct), the reset path (`aud_outsample` zero-initialised alongside
`aud_vol`/`aud_outbuf`, so a reset machine reports silence),
`docs/adr/0029-audio-dma.md` (annotated: the DAC bundle discharged — via a
LIVE register read, `volcntrld` left as the counter phase-reset it is, arc
table unamended — and SRC-4 discharged), the release folder,
`tests/machine/` (a new suite + a golden of the output representation).
**No `aud_volcnt` and no stored product**: the volume is read live in the
accessor (D2/D3), not latched. **Blast radius:** the one added
working field is covered automatically by `machine_state_equal`'s
whole-struct memcmp (the header's memcmp-coverage comments,
`am_chipset.c:214-228`) — no determinism plumbing to add. **No change** to
any arc, counter, interrupt, attach path, or DMA. **Obligations:** (1) the
four audio suites and R0432's `aud_quiet` gate unchanged and green — every
ADR-0029 *observable* is byte-identical (the byte store is additive and
state-neutral); (2) **golden scope:** cross-instance determinism
memcmps are unaffected (both instances store the same new byte), while any
whole-struct golden legitimately changes once `aud_outsample` is non-zero
and is regenerated from the completed engine — `aud_outsample` is by
definition new state, not an ADR-0029 observable; (3) the volume math
checked at 0, 16, 32, 48, 64 against node00DC; (4) the stereo map asserted
(0,3=L; 1,2=R); (5) determinism; (6) a golden of the accessor's output
(`aud_outsample × live volume`) across a known waveform + volume
reproduces byte-for-byte, **and a mid-playback `AUDxVOL` change is
witnessed to take effect without DMA restart** (the live-read proof).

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
- **(E) A volcntrld-loaded volume VALUE latch.** Rejected (the deep
  investigation, `deep_investigation_volume_cadence.md`):
  `volcntrld` reloads the volume COUNTER (a raster phase reset), not the
  value; the DAC reads AUDxVOL live. A value latch loaded only at the
  entry arcs would freeze volume at channel start and break volume
  envelopes (node00E7, RKM node0035) — the opposite of Historical
  Fidelity. The live read (D2/D3) is the faithful model and needs no
  `aud_volcnt` field and no ADR-0029 arc-table change.
- **(F) `volcntrld` on additional arcs (amend ADR-0029's arc table).**
  Rejected: the investigation confirmed the ratified table is correct;
  amending it would be both wrong and an unnecessary re-ratification.

## Consequences

- Paula's audio becomes a consumable representation; the next release's
  HAL audio sink + Pi 4 device make it audible (§34.7).
- ADR-0029's DAC-bundle and SRC-4 deferrals are discharged; the ADR-0008
  audio HAL trigger passes to the next release.
- No ADR-0029 *observable* changes: arcs, counters, interrupts and the
  four audio suites are byte-identical; the byte store is additive. Any
  whole-struct golden regenerates because `aud_outsample` is new state,
  which is expected, not a regression.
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

## Amendment A1 (R0498) — the audio output's low-pass filter, the deferral's trigger having fired

**Status: RATIFIED by Francesco 2026-09-24 ("Ratifico ADR-0045 A1").** The
blind Gate 2 was running when the ratification arrived; its verdict is
recorded in R0498's `docs/gate2_blind_review.md` and any finding is applied
as an erratum before R0498's Gate 5 (the A2 precedent, rule 14). Drafted
by R0498 (`releases/R0498_Audio_Output_Filter/`) out of register row
R-AUD1's fifth reading: with R0496's gaps gone, Francesco still hears
*"piccoli scoppiettii … specialmente nella parte iniziale"* on the board
AND in the host rendering of the machine's own sample stream, and reports
the same demo as measurably less crackly on Amiberry. Evidence and the
corpus sweep: `releases/R0498_Audio_Output_Filter/docs/gate0_research.md`.
Blind Gate 2: that release's `docs/gate2_blind_review.md`.

### A1.1 — Why

This ADR deferred the filter in as many words (Alternatives (D): *"the
filter (node00EE) is a later concern"*; Future implications: *"The
low-pass 'LED' filter (node00EE) … remain later concerns"*). Three things
have fired that deferral:

1. **The corpus specifies the filter, and it is the machine's.**
   node00ED calls it *"the anti-aliasing low-pass filter used in the
   system"* and Figure 5-5 plots its response, whose caption passes *"all
   frequences below about 5kHz"* — **the figure states no order and no
   slope; A1.D2 says why, and the order is convention C-AU2**; node00EE
   adds *"becomes active around 4 KHz"* and *"you cannot clearly hear
   frequencies higher than 7 KHz"*, and node00F0 *"the Amiga's 7 KHz
   cut-off filter"*.
2. **The model emits the unfiltered staircase, and it is audible.**
   Measured over the demo's first 72 s of the machine's own samples:
   plateaus of 2–6 taps (the channels' own 6–12 kHz periods at the
   55,420.2 Hz tap), **11,272 steps above 4,000 and a largest step of
   11,652** on the right channel, none of them coinciding with a DMACON,
   volume or period write. The steps are the sample data's; what is
   missing is the filter whose stated purpose is exactly this.
3. **A listener hears the difference**, and the difference is in the
   direction the filter predicts.

### A1.2 — The decisions

> **[Amendment by ADR-0067 (R0519), RATIFIED by Francesco 2026-10-03.]** A1.D1's `_Static_assert` beside the coefficient table moves with the table into `am_paula.c`. A1.D4: for the new machine the filter's state lives in `am_paula_t`, zeroed by Paula's processing of a RESET entry, which the bus appends at the machine's two calls of `am_chipset_reset` (a harness calling `am_chipset_reset` directly does not zero it); Paula's output is its only mutator; the bus owns the cadence; the determinism coverage moves to `am_paula_state_equal`; "declared LAST in the struct, and the position is a decision" is moot for the new machine (ADR-0067 D1, D5).

- **A1.D1 — The filter exists in the machine's audio output stage.** The
  stereo pair the machine presents to its audio sink is the *filtered*
  output. Paula's registers, DMA, interrupts, channel state machine and
  timing are untouched: the filter is a pure function of the sample
  stream plus its own state, and it reads no machine state but the
  samples — nothing in it reads the CIA (A1.D3). It therefore does not
  disturb ADR-0029's arcs or this ADR's D1–D4.
  **The 64-colour-clock cadence is now the machine's own output-stage
  clock as well as ADR-0046 D2's tap, and that is a §16.3 coupling this
  decision owns rather than leaves implicit:** C-AU2's coefficients are a
  function of the colour clock over it, so it may no longer be changed as
  a Platform Output parameter alone. `AM_CHIPSET_AUD_OUTPUT_CADENCE_CCK`
  names it once, the bus taps on that name, and a `_Static_assert` beside
  the coefficient table pins the two together so the drift cannot be
  silent. Two more consequences the decision states rather than leaves to
  be found: the mix and the filter run on that cadence **whether or not a
  sink is attached** (an A500 carries the network whatever it is plugged
  into, and the machine's state may not depend on who is listening — the
  note in ADR-0046 D2 records it), and **the filtered pair overshoots
  D2/C1's published ±16,384**: a five-pole step peaks at **18,588** and
  the cascade's **ℓ¹ bound is ±23,363** (ℓ¹ gain 1.42595, and it is
  ATTAINED — an input of 16,384 × sign(h[N−1−k]) reaches it on the shipped
  integer code; under C1's real, asymmetric −16,384..+16,256 the reachable
  extremes are +23,207 and −23,335). Both are inside int16 and the pair is
  deliberately unclamped to the mix's bound, because an analog network
  overshoots too.
- **A1.D2 (RE-DECIDED 2026-09-24) — Five poles at 5 kHz, and the ORDER is
  a convention chosen by ear, not a reading of the manual.** The draft
  derived five poles from "flat to ≈ 5 kHz, −30 dB by ≈ 10 kHz ⇒ 30
  dB/octave"; the blind Gate 2 refuted that and the session confirmed it
  at source. Calibrated from Figure 5-5's own tick columns (17, 27, 37 =
  5, 10, 15 kHz ⇒ two columns per kHz, origin at the y-axis, cross-checked
  against Figure 5-6's "4kHz" marker), the 0 dB top ends at ≈ 4 kHz and
  the diagonal meets the −30 dB **floor** at ≈ 7 kHz — and its run is six
  columns because there are six text rows between `0db` and `-30db`. **The
  figure states no order and no slope.**
  **What the corpus does bear**, and what this decision keeps: the knee is
  at 4–5 kHz (node00EE "becomes active around 4 KHz"; the figure "passes
  all frequences below about 5kHz") and the response is gone by 7 kHz
  (node00EE "cannot clearly hear frequencies higher than 7 KHz"; node00F0
  "the Amiga's 7 KHz cut-off filter"; the figure's floor at ≈ 7 kHz).
  **The order is convention C-AU2**: five poles, Butterworth, at 5 kHz —
  **chosen by Francesco 2026-09-24 ("filtro a 5 poli") from the three
  renderings of A1.4**, which is the only instrument that can choose it.
  Owner: Custom Chipset. Trigger: an admitted A500 schematic or a measured
  response of the real network; his ear may also revise it.
  Realised as the standard pair of Butterworth quadratic sections
  (Q = 0.6180, Q = 1.6180) plus the real pole, each bilinear-transformed
  at the tap rate. Measured over the demo's first 72 s **on the shipped
  code: 0 steps above 4,000 on either side** (2,716 and 3,236 largest),
  against 11,272/11,652 and 2,965/10,944 before.
- **A1.D3 (RE-DECIDED 2026-09-24) — There is NO bypass: the reference
  machine is an EARLY Amiga 500, and its filter is always in circuit.**
  node00EE qualifies the control bit explicitly — *"In A2000's with 2
  layer motherboards and **later A500 models** there is a control bit that
  allows the audio output to bypass the low pass filter"* — and the
  ratified machine configuration named no board revision. **Francesco
  settled it 2026-09-24: "amiga early, filtro sempre attivo".** The
  reference machine profile therefore gains *early A500: no audio-filter
  bypass*, CIA-A PA1 drives the power LED's brightness and nothing else,
  and **nothing in the audio path reads the CIA**.
  **C-AU1 is WITHDRAWN.** It was the draft's convention for a polarity the
  corpus does not state, and it had a measured consequence that was itself
  the evidence against it: this demo dims the LED at t ≈ 11.1 s and the
  music starts at t ≈ 19 s, so under C-AU1 the filter was out of circuit
  for every note — while the same demo plays clean on Francesco's own
  A500. The board revision reconciles the record without inventing a
  second filter stage, which node00EE's closing sentence (*"an external
  filter with an appropriate cutoff frequency may be required"*) and
  node00F2 both argue against.
  **Residual R-AU1** (owner: Custom Chipset; trigger: a Roadmap revision
  admitting a later-A500 or A2000 profile — ADR-0020's subject): that
  profile restores the bit, and with it the polarity question the corpus
  does not answer.
- **A1.D4 — Determinism:** the filter is **integer fixed-point**, its
  state lives in `am_chipset_t` and is zeroed by `am_chipset_reset`, so the
  existing cross-instance `memcmp` determinism suites cover it for nothing
  and host and target compute the same bits. No floating point on the
  machine path. **It is declared LAST in the struct, and the position is a
  decision:** every earlier field's offset is asserted somewhere
  (`src/hal/rpi4/main.c` pins `dsk_pt` at 364 and `dsk_fifo` at 384), so a
  field placed beside the audio scalars — where it belongs by subject —
  would move them all. **Owner (§15.6): the chipset owns `aud_flt_*` and
  `am_chipset_audio_filter` is its only mutator; the bus owns the cadence
  it is advanced on.**
- **A1.D5 — What this does NOT decide:** the direct (non-DMA) output path
  (node00EF, still deferred); any second, always-on filter stage (the
  corpus describes none, and node00EE's *"an external filter with an
  appropriate cutoff frequency may be required"* and node00F2 both argue
  against one — A1.3); the platform's own reproduction, which stays
  ADR-0046's and now has a question of its own.
  **Two residuals this amendment makes load-bearing and does not close:**
  - **R-AU2 — the held-byte DC.** D3's disclosed residual (an idle channel
    holds its last byte × live volume and is never forced to zero) now
    passes through a stage with **unity DC gain by construction**, so a
    stopped channel's offset is preserved exactly rather than decaying:
    the real machine's output is AC-coupled and this model has no such
    stage. Deliberate — the low-pass is what the corpus describes, output
    coupling is not — and the amended `test_audio_sink.c` leans on it,
    which is why it is named here. Owner: Custom Chipset. Trigger: an
    audible DC artefact, a source describing the output coupling, or the
    audible-output release D3 already defers to.
  - **R-AU3 — the platform's reconstruction.** The machine now band-limits
    its own output; what the Raspberry Pi's PWM path and elastic resampler
    do with it (anti-imaging, reconstruction) is Platform Output's own
    question and is not answered here. Owner: Platform Output. Trigger:
    the next audio reproduction reading.

### A1.3 — Alternatives considered (§7.5)

- **Leave it out (the status quo).** Rejected: the corpus describes a
  filter in the machine, the machine emits an unfiltered staircase, and
  the difference is audible.
- **One pole at 4.4 kHz** (the "an A500 keeps a first-order RC even when
  the LED filter is bypassed" reading). Measured: 68 steps above 4,000,
  largest 4,631 — better than none, worse than the figure's own shape.
  **Not adopted because the corpus does not carry it**: no node describes
  a second stage or a first-order response, and §6.4 forbids asserting
  one. It was the second of the three renderings Francesco listened to on
  2026-09-24, and he chose five poles: **C-AU2 records that choice, and
  this bullet records what it was chosen against.**
- **Put the filter in Platform Output** (the placement Francesco's brief
  proposed, in the shape of ADR-0046 R1's underrun-hold policy).
  Rejected, and this is the amendment's one real architectural argument:
  the filter is a property of the **Amiga 500**, not of the Raspberry Pi
  — it is in the machine on every A500 whatever the machine is plugged
  into — and the instrument that reproduces the crackle
  (`run_audiotap`) taps the *machine*, so a Platform Output filter would
  leave the machine's own output unfiltered and make the host and the
  board disagree about what the machine emits. Under §7.3 Historical
  Fidelity outranks the convenience of keeping `src/machine/` untouched.
  The constraint the brief was protecting — that Paula's state stay
  cycle-exact — is met by A1.D1 and A1.D4 instead.
- **A higher-order or measured-from-hardware response.** Deferred: it
  needs a source the project has not admitted. **C-AU2's trigger covers
  it** (an admitted A500 schematic or a measured response of the real
  network).

### A1.4 — What Francesco is asked

1. **Ratify or reject A1** — *granted 2026-09-24, "Ratifico ADR-0045 A1"*.
2. **Listen and choose the shape** — *answered 2026-09-24, "filtro a 5
   poli"; recorded as convention C-AU2 in A1.D2.*
3. **Which A500** — *answered 2026-09-24, "amiga early, filtro sempre
   attivo"; recorded in A1.D3, C-AU1 withdrawn, residual R-AU1 opened.*

### A1.5 — Gate 3 bounds and Gate 4 obligations

- Files: `include/aminds/am_chipset.h` (the filter's state, the cadence
  constant and the declaration), `src/machine/am_chipset.c`
  (`am_chipset_reset` and the filter itself) and **`src/machine/am_bus.c`**
  — the draft said "nothing else in `src/`", and the cadence split is why
  that was wrong: recorded here as a rule-14 deviation rather than left to
  be noticed. The mix and the filter had to become unconditional for the
  machine's state to stay independent of whether a sink is attached.
  **And six files outside `src/machine/`, for three reasons.** Because the
  struct grew by the filter's 80 bytes and ADR-0054 D5 obliges every
  release that touches it to re-measure: `src/hal/rpi4/main.c` and
  `src/hal/rpi4/mmu.h` (the `sizeof(am_machine_t)` static assertion and
  the figure in its prose, 1,333,048 → **1,333,128**) and
  `tests/machine/test_disk_drive.c` (two more assertions of the same
  figure, amended where they live). Because the **sink's published
  contract changed**: `include/aminds/am_audio_sink.h` and
  `include/aminds/am_bus.h` — what the sink receives is the filtered pair,
  and its bound. And because the new suite needs wiring: `CMakeLists.txt`.
  *[Corrected twice: at the blind Gate 2's third attempt (C-3, the three
  `sizeof` sites) and at its fourth (C-5, the two headers its own C-2
  repair had changed in the same commit that declared the list complete,
  plus the CMake wiring). A bound is not corrected until it is swept.]*
- Tests in R0498's own `tests/`: the filter's step and impulse responses
  against hand-computed fixed-point values; unity DC; decay to exactly
  zero; **that /LED reaches neither the output nor the state** (there is
  no bypass to test "both ways"); reset zeroes the state; a machine that
  never plays audio leaves it zero; determinism across two instances.
  Amended where they live: ADR-0046 D2/C3's three assertions in
  `tests/machine/test_audio_sink.c` — which now also runs a scratch output
  stage per tap, so the equality is checked while the signal MOVES and not
  only on a DC plateau — and `tests/check_bus_discipline.sh` gains check
  (8), the output stage's one mutator call site.
- Gate 4: `run_audiotap` over the demo's first 72 s on the merged code —
  **0 steps above 4,000** on either channel (met: 2,716 and 3,236 largest,
  against 11,272/11,652 and 2,965/10,944 before); host `verify` rc 0; the
  boot image built and checked; and the R-PO ladder read once on the board
  against ADR-0052's **busy+output ≥ 1.15×** bar, because the filter is
  unconditional per-tap work on the machine path — measured, not
  asserted.
- Board: Francesco hears the demo.

### A1.6 — Gate 3's finding, and how Francesco settled it (SUPERSEDED IN PART by A1.D2/A1.D3 as re-decided)

Recorded at Gate 3, 2026-09-24, because it is the first thing the
implementation showed and it bears on a convention this amendment
created.

**Measured on the merged code**, over the demo's first 72 s of the
machine's own samples (`run_audiotap`, steps above 4,000 on each side):

| | right | left |
|---|---|---|
| before A1 | 11,272 (max 11,652) | 2,965 (max 10,944) |
| **A1 as ratified, the guest driving /LED** | **11,272 (max 11,652)** | **2,965 (max 10,944)** |
| A1 with the filter forced engaged | **0 (max 2,716)** | **0 (max 3,236)** |

The filter works, and it removes the crackle by the measure — **but this
demo bypasses it.** Traced on the host: the guest drives CIA-A PA1 to 1 at
frame 556 (t ≈ 11.1 s) and leaves it there, while the music starts at
t ≈ 19 s. Under **C-AU1** (PA1 = 1 ⇒ bypass) the filter is therefore out of
circuit for every note Francesco hears, and A1 as ratified changes nothing
for this demo.

**The machine's own admitted evidence disputes that.** Francesco's A500
plays this same demo — the same program, dimming the same LED — and he
reports *"si sente tutto alla perfezione"* (2026-09-23, admitted as
original-software-on-original-hardware evidence, gross outcome, 2026-09-10).
If the demo dims the LED on his A500 too, then on real hardware the output
is still smoothed with the LED dim, and exactly one of two things is true:

1. **C-AU1's polarity is inverted** — PA1 = 1 engages — which the corpus
   does not exclude, since it states the bit and never its sense
   (node00EE names the bit; node014A gives only `PA1..LED* led light
   (0=bright)`); or
2. **a second stage is always in circuit**, which node00ED's *"the
   anti-aliasing low-pass filter used in the system"* would then describe
   and node00EE's bypass would leave alone. The corpus describes no such
   split, so the model may not invent one (§6.4).

**The observation that settles it costs no capture and no sitting:** when
the demo runs on his A500, **does the power LED go dim?** If it does and
the sound is still clean, reading 1 or 2 holds and C-AU1 is wrong as
written; if the LED stays bright, C-AU1 is right and the demo never
bypasses on hardware — in which case the Aminds model is driving /LED
differently from the real machine, which is a CIA question, not an audio
one. **This is C-AU1's trigger, fired at Gate 3 and put to Francesco.**

**He answered on 2026-09-24: "filtro a 5 poli, amiga early, filtro sempre
attivo."** Reading 1 and reading 2 are both set aside: the reference
machine is an early A500, node00EE's control bit does not exist on it, the
network is always in circuit, and C-AU1 is withdrawn (A1.D3 as
re-decided). On the shipped code the demo's first 72 s now measure **0
steps above 4,000 on either side** — the row above that reads "unchanged"
was the state of the tree before this answer.

---

## Annotation by R0583 (ADR-0094, RATIFIED by Francesco 2026-12-08, "a: ratifico (Recommended)", form B "a: assembly, forma B (Recommended)"); placed at R0583's Gate 3, 2026-12-08

The clauses above are kept as they were ratified; this note records what ADR-0094 (docs/adr/0094-neon-kernels.md, its Amends table 0094.A) changes or annotates in them.

- **Amendment A1, the filter (row 13, AMENDS).** The filter and the mix are also written as a lane form, `am_pa_tap_neon` (`src/machine/am_pa_neon.S`, two lanes L and R, the sections and the real pole in the scalar's order), proved equal on every state where the scalar text is defined; the scalar text, moved verbatim into `pa_tap_scalar`, stays the contract; the coefficients are R0498's numbers, unchanged, moved to `src/machine/am_pa_coef.h` so that the assembly reads the same text.
