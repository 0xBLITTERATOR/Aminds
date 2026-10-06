# ADR-0046 — The HAL audio sink: the Platform Output boundary for audio

- **Status:** **RATIFIED by Francesco, 2026-09-05** (post-Gate-2, the  **Amended by ADR-0067 (R0519, ratified 2026-10-03)** in the clauses that carry its inline note.
  seven Gate-2 conditions applied); **FROZEN (Gate 5) 2026-09-05** with
  R0438. **Three ratification
  conditions recorded:** (R1) the underrun policy (hold last sample, D4) is
  a **Platform Output behaviour, NOT behaviour of the emulated machine** —
  labelled as an output-layer convention, not a Historical-Fidelity claim;
  (R2) the device-side ring is single-producer/single-consumer and the
  interface passes samples BY VALUE, so a future multicore build needs a
  lock-free queue but **no change to the interface shape**; (R3) R0438's
  bring-up produces the **audio-path cost** the RTF-3-closure condition
  requires, and the **framebuffer-path cost (R0436) remains owed and is
  recorded together** with it.
  The blind Opus Gate 2 review (PASS WITH CONDITIONS, attempt 1) and its
  seven applied conditions, and the Gate 3 notes, are recorded in
  `releases/R0438_Audio_Sink/docs/adr_history.md`. Release document:
  `releases/R0438_Audio_Sink/R0438_Audio_Sink.md`. **D2 ANNOTATED by ADR-0045 Amendment A1 (R0498), RATIFIED 2026-09-24:** the mix and the machine's audio output filter run on D2's cadence whether or not a sink is attached, and what the sink receives is the mix through that filter; C1's published ±16,384 becomes **18,588 for a full-scale step and ±23,363 as the cascade's ℓ¹ bound** after it, both inside int16; the cadence constant is now shared with the machine and may not be changed as a Platform Output parameter alone.
- **Date:** 2026-09-05.
- **Release:** R0438 (Platform Output — the HAL audio sink + Pi 4 audio).
  Gate 0 record: `releases/R0438_Audio_Sink/docs/research_gate0.md` —
  F-AS1–F-AS6.
- **Discharges:** **ADR-0008's deferred abstract HAL interface, AUDIO
  half** — the half ADR-0029 D8 re-pointed to "the release that gives
  audio a physical output," and which R0436 (video half) left to a later
  release. This ADR is that interface for audio; it mirrors ADR-0044's
  display sink.
- **Ground truth:** Manifest §21.4 (the audio pipeline), §14.4 (HAL
  boundaries), §6.3 (architectural authority), §2170 ("audio output must
  emerge from Paula hardware behavior"), §34.5/§34.7; Exec v1.4 §4.4 and
  `ANNEX_Reactivity_Mechanisms.md` §A.3 (the deferred elastic-audio /
  DAC-clock decision); the BCM2711 PWM/audio path (the bring-up VERIFY).
  Emu68/WinUAE not consulted.

## Context

R0437 (ADR-0045) made Paula's audio a consumable representation —
`am_chipset_audio_output()` returns the four channels' current signed
samples (`sample × live AUDxVOL`) and their stereo sides — with no
consumer: the audio is computed and inaudible, as Denise's Display
Representation was before R0436. Manifest §34.7 makes observability
mandatory, and §21.4 fixes the pipeline `Paula audio → representation →
buffering → physical output`. This release builds the last two arrows for
the reference platform: a HAL audio sink (the platform-output boundary)
and its Pi 4 audio-device implementation. It decides the BOUNDARY and the
mix, and deliberately does NOT decide the elastic-audio resampling or the
two-physical-clocks/DAC-clock governor (Exec §4.4, §A.3) — undecidable
without measuring what the Pi 4 audio path accepts, and this release is
the instrument that produces that measurement (F-AS4), exactly as R0436
deferred the display governor.

## Decisions

### D1 — The sink is a callback boundary, a mixed stereo sample, modelled on the display sink (ADR-0044)

A new header `include/aminds/am_audio_sink.h` declares:

```c
typedef void (*am_audio_sample_fn)(void *ctx, int16_t left, int16_t right);

typedef struct am_audio_sink {
    am_audio_sample_fn on_sample;   /* one mixed stereo sample at the tap rate */
    void              *ctx;
} am_audio_sink_t;
```

The struct shape is the display sink's (`am_display_sink`, ADR-0044) and
the input bridge's callback-plus-context (ADR-0034): a function-pointer
boundary the platform implements and the bus invokes. `on_sample` delivers
one MIXED stereo sample — `left`/`right` are signed 16-bit. It is OPTIONAL
— NULL by default (`am_bus_init`), so every existing host suite and the
R0375 guest run bit-identically with no sink attached, exactly as the
R0396 trace hook and the R0436 display sink are off by default. Per mixed
STEREO SAMPLE, not per channel and not per block, because (a) the two
channels on a side must be summed for output (F-AS3) and the machine is
where the representation and its side map live, and (b) a per-sample
boundary is the simplest a ring-buffered device needs and keeps the sink
free of buffering policy.

### D2 — The bus mixes and taps at a fixed rate; the boundary stays one-directional (§14.2, §14.3, §21.4)

> **[Amendment by ADR-0067 (R0519), RATIFIED by Francesco 2026-10-03.]** Declared under Manifest §6.3 and §14.4. For the new machine the bus appends the output stage's eight inputs to the line record at the cadence clock and Paula's output (ADR-0067 D2–D3) produces the sample; the bus calls `on_sample` from `am_bus_deliver_samples` at the hpos-0 hook, at the end of every step, at the sink's attach/detach and at the end of a machine reset; the sink's interface is unchanged. The cadence predicate stays stateless; the bus appends Paula's entries and holds the sample ring's read index. "A faulting cycle publishes no sample" → and a failure at an hpos-0 clock also leaves the closed record's samples undelivered until the next delivery point. The A1 annotation's "the low-pass filter's own state, in `am_chipset_t`" → in `am_paula_t`, advanced by Paula's output.

> **[Amended by ADR-0072 (R0528), RATIFIED by Francesco 2026-10-06.]** **For a logged machine the bus appends the sample at those points and `on_sample` is called by the drain** — at the end of every step, a reset's end, a sink's attach or detach, or when the log is full (D3, D5). A machine without a log is unchanged.

The sink is invoked by a **NULL-guarded, STATELESS tap on `am_bus_t`**,
the true shape of the R0436 display hook (which fires on `timing->hpos == 0`
and mutates nothing when no sink is attached): in `enter_one_cck`, after a
successful (`AM_OK`) tick, when a sink is attached and **`timing->cck % 64
== 0`** (a stateless predicate — no tap-counter field, so the bus gains no
new state and an unattached run is bit-identical) *[ADR-0045 Amendment A1
(R0498), RATIFIED 2026-09-24: the MIX and the machine's audio output
filter now run on this cadence WHETHER OR NOT A SINK IS ATTACHED — an
A500 carries that network whatever it is plugged into — while the SINK
CALL stays behind the NULL guard exactly as written here. D2's substance
is untouched and is now true of more of the machine, not less: the bus
still gains no state, the predicate is still stateless, the mix is still
by the accessor's published side map, and an attached run and an
unattached run are still bit-identical in machine state. What the sink
RECEIVES is the mix through the output stage, so C3's equality is exact
at a settled tap; `tests/machine/test_audio_sink.c` is amended where it
lives and asserts it there.]*, the tap reads
`am_chipset_audio_output` and MIXES BY THE ACCESSOR'S PUBLISHED SIDE MAP —
`left = Σ sample[x] where side[x] == LEFT`, `right = Σ where side[x] ==
RIGHT` — never a hardcoded channel list, so the SRC-4 assignment ADR-0045
D4 owns is not re-encoded here (No Hidden Coupling). It then calls
`on_sample(left, right)`. **The tap gates on `AM_OK`:** a faulting
cycle publishes no sample. **K = 64 colour clocks** is a TIME-DOMAIN
guarantee: 64 CCK is shorter than the Amiga's minimum output sample
period (≈ 124 CCK at the fastest AUDxPER), so every distinct output sample
the model produces is tapped at least once — it is NOT a frequency-domain
anti-aliasing claim, and a tap remains a point-sample of a value that may
change between taps; true rate-matching/resampling is the elastic release's
(§A.3). (For reference the PAL colour clock is 3 546 895 Hz — `am_timing.h`
— giving a 55.4 kHz tap; the ≈ 28.9 kHz "fastest output" figure is NTSC,
PAL ≈ 28.6 kHz; the exact figure does not bear on the 64 < 124 CCK
argument.) Each channel's sample is −8192..+8128 (R0437 D2), so a
two-channel side sum is −16 384..+16 256, well within int16 — no
saturation. The bus owns the call site (it owns the
per-CCK loop); the platform owns the implementation; neither the chipset
nor any engine calls the sink (§14.2/§14.3). The tap READS the
representation and mutates no model state *[ADR-0045 Amendment A1
(R0498), RATIFIED 2026-09-24: the tap's code block now also ADVANCES the
machine's audio output stage — the low-pass filter's own state, in
`am_chipset_t` — and it does so unconditionally, so what is true is the
stronger statement: the BUS mutates no model state, the tap's predicate
is still stateless, and an attached run and an unattached run are still
bit-identical. What the sink receives is the mix through that stage.]*; every ADR-0045/ADR-0029
observable is untouched. The wiring is `am_machine_init`'s via a
machine-layer helper (`am_machine_attach_audio_sink`), ADR-0015 E3, the
same place the bus, chipset and display sink are wired, keeping the HAL
sink type out of the machine's own header (§14.3).

### D3 — Free-running delivery: elastic audio and the DAC-clock governor are deferred (F-AS4)

The mixed stereo stream is delivered to the device **free-running**: the
tap produces samples at the fixed K = 64 model rate; the device plays them
at its own physical rate; the mismatch (drift, underruns) is **measured,
not corrected**. The **elastic-audio** mechanism (§A.3: a shallow ring
buffer whose damped fill-level follower applies bounded resampling to
absorb machine-vs-DAC-clock drift) and **which physical clock the governor
paces to** (Exec §4.4) are DEFERRED to the next release, which consumes
this release's measurements — the same deferral R0436 made for the display
governor. This release's whole pacing content is "none, and here is why."

### D4 — The device buffer is a simple ring the device drains (named, not deferred)

> **Amended in place 2026-09-11 (R0454, ADR-0056, ratified; annotated at
> R0454's Gate 3).** "The Pi 4 audio device drains it at its physical rate"
> now means a DMA-Lite channel paced by PWM1's DREQ, draining a chain of
> 8 × 256-pair segments that the producer (`am_audio_rpi4_drain`) refills from
> this ring (ADR-0056 D1–D5). **R1 is kept**, re-implemented rather than
> redefined: every segment is followed by its own self-linked hold of its last
> pair, so an engine that outruns the producer replays exactly the last
> delivered pair (ADR-0056 D5). The polled drain below survives as the
> disclosed, self-testing fallback (ADR-0056 D7).

Delivery needs a buffer, so it is stated as a decision (not deferred, as
R0436 named its single-buffer policy): `on_sample` writes into a
**single-producer/single-consumer ring buffer**; the Pi 4 audio device
drains it at its physical rate. On underrun (empty) the device **repeats the last
delivered sample** (a hold — one stated policy; it avoids the click a
forced-silence gap would make). **This underrun policy is a PLATFORM
OUTPUT behaviour, not the emulated machine's (ratification condition R1):**
it is a convention of the output layer, carries no Historical-Fidelity
claim about Paula, and never feeds back into the machine model. The ring
is single-producer/single-consumer and the interface passes samples by
value, so a future multicore build needs a lock-free queue but no change
to the interface shape (R2). Double-buffering, the depth as a declared
latency figure, and the drift control loop are the elastic release's
(§A.3). "No pacing" is true of the resampler/governor, not of
the buffer, which exists.

### D5 — The bring-up VERIFY items are Francesco's Bare-Metal Target Validation (§34.5)

> **Completed in part 2026-09-09 by R0447 (the range/divisor VERIFY).** The
> "wanted sample rate" is the tap's own: 3,546,895 / 64 = 55,420 pairs/s
> (D2). R0438's default (54 MHz / 2 / 1024 = 26,367/s) was the documented Pi
> choice, not a measured match; under the Real-Time Governor (ADR-0052) it
> drops every other sample. R0447 set DIVI 1 / range 974 → 55,441/s at
> 9.93 bits first; the board does not run the PWM at the undivided 54 MHz
> (boot 1: 38 pairs/s), so the shipped form is the pre-declared fallback
> **DIVI 2 / range 487 = 27 MHz / 487 = 55,441.5 pairs/s at 8.93 bits** —
> Platform Output convention C-AO-R1, Francesco's to ratify with that
> release. The VERIFY's reading (boot 10, `tests/target/07-…`): the
> resampling controller's steady-state step 0.9996–1.0001 (the PWM
> consumes within ±0.05 % of the tap's 55,420/s — the stage's own "drain
> rate over ~3 s" print reads 1 % low because its window includes the
> ring's pre-fill, a method bias, not the clock); paced run `ring_dropped`
> 0, `underruns` 0, `final_fill` ≈ 1,918 of 2,048; the scale clean by ear
> once every core-blocking wait feeds the FIFO (the flip's mailbox wait was
> the last one: 7 empty-FIFO drains and a 1,846 µs gap in 9 s without the
> hook, 0 and 29 µs with it). Standing rule from that boot: under polled
> delivery no wait on the core may exceed the FIFO's 144 µs; the durable
> form is DMA delivery, its own ADR.
>
> **Amended in place 2026-09-11 (R0454, ADR-0056, ratified; annotated at
> R0454's Gate 3).** On the DMA path this standing rule is replaced by
> ADR-0056 D3's protected interval (27.7 ms of wall time from a call that
> leaves six fresh segments queued). It survives for the polled fallback
> (ADR-0056 D7) as a **conservative** rule: the FIFO is 64 words, so the true
> figure is ≈ 577 µs (datasheet Figure 14 and §8.1; R0447 boot 2's data;
> R-AD3, pending its direct VERIFY, ADR-0056 D8.10).

Which Pi 4 audio device (PWM onto the 3.5 mm A/V jack, I2S, or HDMI
audio), its clock divisor, sample format and achievable buffer
depth/latency, and whether the free-running rate is audibly acceptable,
are confirmed on the board by Francesco — the BCM2711 peripherals
datasheet and the firmware are the authority (F-AS0 VERIFY), the board the
arbiter. The host mock (D6) proves the model-side path with no hardware.

### D6 — The mapping, the host mock, and Gate 3 bounds / Gate 4 obligations

> **[Amendment by ADR-0067 (R0519), RATIFIED by Francesco 2026-10-03.]** Condition C7's predicate ("`am_chipset_audio_output(` appears in `src/machine/*.c` only in `am_bus.c`") → the stage's arithmetic in `am_paula.c` is called only from `am_paula_process`, `am_bus_deliver_samples(` only from `am_bus.c` and `am_machine.c`, and the retired accessor nowhere (ADR-0067 D5). The host mock and obligation (2), "at the tap instants" → each tap's sample, delivered by the end of the step that executed it.

- **The host mock:** a test `am_audio_sink` that records every
  `on_sample` into a host buffer; the Gate 4 suite runs a known Paula
  waveform (a channel playing a sample at a known period + volume, and a
  two-channel same-side case) with the mock attached and checks that the
  mixed stream is exactly `am_chipset_audio_output` summed per side at the
  tap instants (the sink adds and drops nothing) — the observability proof
  that needs no board.
- **Files:** `include/aminds/am_audio_sink.h` (new), `src/machine/am_bus.c`
  and `include/aminds/am_bus.h` (the optional sink field on `am_bus_t`, its
  attach/detach, and the NULL-guarded stateless (`timing->cck % 64`) mix+call in
  `enter_one_cck`; `am_bus_init` NULLs it), `src/machine/am_machine.c`
  (the wiring at `am_machine_init`, E3), `tests/check_bus_discipline.sh`
  (a check that the audio sink is reached only from its licensed layer —
  the greppable predicate: `am_chipset_audio_output(` appears in
  `src/machine/*.c` only in `am_bus.c`, mirroring R0436's display-sink
  guard; like that guard it EXCLUDES the accessor's defining TU
  `am_chipset.c` as well as the licensed caller `am_bus.c`), `src/hal/rpi4/` (the audio device + its ring, wired in `main.c`),
  `tests/machine/test_audio_sink.c` (new, the mock), `CMakeLists.txt`, the
  release folder, ADR-0008 (annotated: the audio half discharged).
- **No `src/machine/` engine change** beyond the one optional tap call
  site; the representation (R0437) and every engine are untouched. **No
  frozen suite changes** (the sink is off by default: `verify` unchanged
  except the new suite — a claim the sweep verifies).
- **Obligations:** (1) host `verify` unchanged with no sink attached; (2)
  the mock receives the mixed stream, matching the summed representation at
  the tap instants; (3) the sink NULL by default, asserted; (4) the Pi 4
  audio device and Paula audible on hardware — Francesco's bare-metal step
  (§34.5), handed off; (5) the audio path's rate/latency/drift measured —
  recorded for the elastic release.

## Alternatives considered and rejected

- **(A) A per-channel sink (four callbacks, mix in the HAL).** Rejected:
  the two-channels-per-side sum is machine knowledge (the representation's
  side map, SRC-4), and pushing it into every board's HAL duplicates it;
  the machine mixes once, the sink stays a stereo boundary.
- **(B) A per-block sink (deliver N samples per call).** Rejected for the
  first release: it forces a buffering policy into the boundary; the
  per-sample sink + a device-side ring (D4) is simpler and defers depth to
  the elastic release. A block form is accepted-rework if measurement
  shows the per-sample call rate too costly.
- **(C) Draw audio directly from the representation in the HAL, no
  interface.** Rejected: §14.4 requires the HAL behind "the same
  interface" across boards; §6.3 forbids an ad-hoc boundary.
- **(D) Decide elastic audio / the DAC-clock governor now.** Rejected:
  Exec §4.4 and §A.3 say it is decided by measuring what the Pi 4 audio
  path accepts, and that measurement needs this release's device to exist.
  Deciding it now would be fabricated (§6.4). Deferred, this release the
  instrument.
- **(E) Tap at the exact Amiga output rate (event-driven, one sample per
  channel period).** Rejected: the four channels have independent periods,
  so there is no single event rate; a fixed oversampling tap (D2) captures
  every change and yields a regular stream the device can drain.

## Consequences

- The audio output representation gets its first consumer; Paula is
  audible on the reference hardware (§34.7).
- ADR-0008's deferred HAL interface is fully discharged (video at R0436,
  audio here); input reuses the pattern if it ever needs a sink.
- The machine model gains one optional tap call site and no engine change;
  the sink off by default keeps every existing run bit-identical.
- The elastic-audio / DAC-clock decision (Exec §4.4, §A.3) is explicitly
  deferred with this release as its instrument.
- The first Platform-Output audio cost and latency are added. **R0438's
  bare-metal bring-up produces the audio-path cost the RTF-3-closure
  condition requires (R3); the framebuffer-path cost from R0436 remains
  owed and is recorded together with it** in the live register — the two
  Platform Output costs feed the RTF-3 closure decision together, not
  release by release in isolation.

## Future implications

- The elastic-audio release consumes this release's rate/latency/drift
  measurements and builds the ring-buffer resampler (§A.3), deciding the
  governor's audio reference clock (§4.4) with the display pacing release.
- The Paula "LED" low-pass filter (node00EE) and the direct (non-DMA)
  audio path (node00EF) remain later concerns, in the model not this HAL.
