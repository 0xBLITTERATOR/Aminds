# ADR-0046 — The HAL audio sink: the Platform Output boundary for audio

- **Status:** **RATIFIED by Francesco, 2026-09-05** (post-Gate-2, the
  seven conditions applied), authorised to Gate 3. **Three ratification
  conditions recorded:** (R1) the underrun policy (hold last sample, D4) is
  a **Platform Output behaviour, NOT behaviour of the emulated machine** —
  labelled as an output-layer convention, not a Historical-Fidelity claim;
  (R2) the device-side ring is single-producer/single-consumer and the
  interface passes samples BY VALUE, so a future multicore build needs a
  lock-free queue but **no change to the interface shape**; (R3) R0438's
  bring-up produces the **audio-path cost** the RTF-3-closure condition
  requires, and the **framebuffer-path cost (R0436) remains owed and is
  recorded together** with it. Gate 2 review:
  `releases/R0438_Audio_Sink/docs/gate2_review_attempt1.md` (PASS WITH
  CONDITIONS; C1–C7 applied).
  Blind Opus review
  (`releases/R0438_Audio_Sink/docs/gate2_review_attempt1.md`): the boundary
  is sound and faithfully reuses the ADR-0044/ADR-0045 pattern; seven
  bounded conditions applied — C1 range −8192..+8128; C2 the tap is a
  STATELESS `timing->cck % 64 == 0` predicate (no new bus state, not a
  counter); C3 mix by the accessor's published side map, not a hardcoded
  channel list; C4 the K=64 guarantee restated time-domain (64 < the ~124-CCK
  min output period), NTSC/PAL figures corrected; C5 the tap gates on
  `AM_OK`; C6 one underrun policy (hold last sample); C7 the discipline
  guard excludes the defining TU. **Francesco's ratification — the one hard
  stop (§6.3: a HAL boundary is never modified unilaterally).** This ADR is
  NOT pre-authorised (unlike ADR-0045, which only discharged ADR-0029's
  pre-committed deferrals): it proposes a genuinely new HAL boundary. On
  ratification, the review trail moves to
  `releases/R0438_Audio_Sink/docs/adr_history.md` at Gate 5.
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

The sink is invoked by a **NULL-guarded, STATELESS tap on `am_bus_t`**,
the true shape of the R0436 display hook (which fires on `timing->hpos == 0`
and mutates nothing when no sink is attached): in `enter_one_cck`, after a
successful (`AM_OK`) tick, when a sink is attached and **`timing->cck % 64
== 0`** (a stateless predicate — no tap-counter field, so the bus gains no
new state and an unattached run is bit-identical; C2), the tap reads
`am_chipset_audio_output` and MIXES BY THE ACCESSOR'S PUBLISHED SIDE MAP —
`left = Σ sample[x] where side[x] == LEFT`, `right = Σ where side[x] ==
RIGHT` — never a hardcoded channel list, so the SRC-4 assignment ADR-0045
D4 owns is not re-encoded here (C3, No Hidden Coupling). It then calls
`on_sample(left, right)`. **The tap gates on `AM_OK` (C5):** a faulting
cycle publishes no sample. **K = 64 colour clocks** is a TIME-DOMAIN
guarantee (C4): 64 CCK is shorter than the Amiga's minimum output sample
period (≈ 124 CCK at the fastest AUDxPER), so every distinct output sample
the model produces is tapped at least once — it is NOT a frequency-domain
anti-aliasing claim, and a tap remains a point-sample of a value that may
change between taps; true rate-matching/resampling is the elastic release's
(§A.3). (For reference the PAL colour clock is 3 546 895 Hz — `am_timing.h`
— giving a 55.4 kHz tap; the ≈ 28.9 kHz "fastest output" figure is NTSC,
PAL ≈ 28.6 kHz; the exact figure does not bear on the 64 < 124 CCK
argument.) Each channel's sample is −8192..+8128 (R0437 D2, C1), so a
two-channel side sum is −16 384..+16 256, well within int16 — no
saturation. The bus owns the call site (it owns the
per-CCK loop); the platform owns the implementation; neither the chipset
nor any engine calls the sink (§14.2/§14.3). The tap READS the
representation and mutates no model state; every ADR-0045/ADR-0029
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

Delivery needs a buffer, so it is stated as a decision (not deferred, as
R0436 named its single-buffer policy): `on_sample` writes into a
**single-producer/single-consumer ring buffer**; the Pi 4 audio device
drains it at its physical rate. On underrun (empty) the device **repeats the last
delivered sample** (a hold — one stated policy, C6; it avoids the click a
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

Which Pi 4 audio device (PWM onto the 3.5 mm A/V jack, I2S, or HDMI
audio), its clock divisor, sample format and achievable buffer
depth/latency, and whether the free-running rate is audibly acceptable,
are confirmed on the board by Francesco — the BCM2711 peripherals
datasheet and the firmware are the authority (F-AS0 VERIFY), the board the
arbiter. The host mock (D6) proves the model-side path with no hardware.

### D6 — The mapping, the host mock, and Gate 3 bounds / Gate 4 obligations

- **The host mock:** a test `am_audio_sink` that records every
  `on_sample` into a host buffer; the Gate 4 suite runs a known Paula
  waveform (a channel playing a sample at a known period + volume, and a
  two-channel same-side case) with the mock attached and checks that the
  mixed stream is exactly `am_chipset_audio_output` summed per side at the
  tap instants (the sink adds and drops nothing) — the observability proof
  that needs no board.
- **Files:** `include/aminds/am_audio_sink.h` (new), `src/machine/am_bus.c`
  and `include/aminds/am_bus.h` (the optional sink field on `am_bus_t`, its
  attach/detach, the tap counter, and the NULL-guarded mix+call in
  `enter_one_cck`; `am_bus_init` NULLs it), `src/machine/am_machine.c`
  (the wiring at `am_machine_init`, E3), `tests/check_bus_discipline.sh`
  (a check that the audio sink is reached only from its licensed layer —
  the greppable predicate: `am_chipset_audio_output(` appears in
  `src/machine/*.c` only in `am_bus.c`, mirroring R0436's display-sink
  guard; like that guard it EXCLUDES the accessor's defining TU
  `am_chipset.c` as well as the licensed caller `am_bus.c`, C7), `src/hal/rpi4/` (the audio device + its ring, wired in `main.c`),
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
