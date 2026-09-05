# R0438 (Platform Output — the HAL audio sink + Pi 4 audio) — Gate 0 research record

**Status:** COMPLETE 2026-09-05. **Protocol:**
`docs/guides/GATE0_RESEARCH_PROTOCOL.md`. **Milestone:** Platform Output
(Roadmap v1.4, "make the reconstructed machine seen and heard"). R0436
made it *seen* (the display framebuffer + HAL display sink); R0437 built
the machine-side audio output representation; this release makes it
*heard*. **Model in force:** the session model; no project pin.

**Why this release, and why now.** R0437 (ADR-0045) completed Paula's
audio output representation — `am_chipset_audio_output()` returns the four
channels' current signed samples (`sample × live AUDxVOL`) and their
stereo sides — but with **no consumer**: the audio is computed and
inaudible, exactly as Denise's Display Representation was before R0436.
This release gives it its first physical consumer — a HAL **audio sink**
and a Pi 4 audio device — and discharges the AUDIO half of ADR-0008's
deferred abstract HAL interface, the half ADR-0029 D8 re-pointed to "the
release that gives audio a PHYSICAL output." It is the audio counterpart
to R0436 and reuses the ADR-0044 display-sink pattern.

## Scope researched

The `am_chipset_audio_output` representation → **HAL audio sink** → Pi 4
audio device path (Manifest §21.4, §14.4): how the four per-channel
samples are mixed to stereo (sum the two channels on each side — the
mixing R0437/ADR-0045 D5 deferred to "the sink release"), delivered across
a HAL boundary the machine calls and the platform implements, and output
by a Pi 4 audio device. What this release must and must NOT decide —
specifically that the **elastic-audio** mechanism (§A.3: a ring buffer
whose worker resamples to absorb drift between machine sample production
and the physical DAC clock) and the **two-physical-clocks** decision (Exec
§4.4 — the audio DAC clock is one of the two) are DEFERRED, exactly as
R0436 deferred the display governor, because they are decided by measuring
what the Pi 4 audio path accepts, and this release is the instrument that
produces that measurement.

## Sources, three families

- **Normative (the Manifest):** §21.4 (the audio pipeline — "preserve the
  relationship between Paula audio generation, DMA timing, audio buffering
  and physical output"; "must avoid introducing timing behavior that
  changes the original machine experience"); §14.4 (audio output is a
  named HAL responsibility behind "the same interface" across boards);
  §2170 ("Audio output must emerge from Paula hardware behavior");
  §34.5/§34.7 (bare-metal validation includes audio; observability);
  §6.3 (a HAL boundary is never modified unilaterally — this release's ADR
  is the proposal, its ratification Francesco's).
- **Advisory (Exec Architecture v1.4 and annexes):** §4.4 (the two
  physical clocks — the audio DAC clock is independent of the machine's 1×
  rate; the governor paces to one, the other absorbs drift — DEFERRED
  here); `ANNEX_Reactivity_Mechanisms.md` §A.3 (elastic audio: a shallow
  ring buffer whose depth IS the latency, a damped fill-level follower
  applying bounded resampling — the mechanism this release's successor
  owns, named so this release does not invent it); `ANNEX_Latency_Budget_Platform_Output.md`
  (the audio latency budget and its per-stage buffer-depth figure).
- **Platform ground truth (the BCM2711):** the Pi 4 analog audio path is
  PWM driven onto the 3.5 mm A/V jack; HDMI audio and I2S are the
  alternatives. The exact device (which GPIO/PWM channels, the clock
  divisor, or an I2S/HDMI route), the sample format and the buffer
  mechanism are the bring-up VERIFY (§34.5, Francesco's); the BCM2711
  peripherals datasheet (PWM, clocks) and the firmware are the authority,
  the board the arbiter. No Pi 4 audio HAL exists in the tree yet.

## Findings

### F-AS1 — The pipeline's last two arrows are this release's (§21.4, §14.4)

`Paula audio generation → audio output representation (R0437) → audio
buffering → physical output`. The first two exist. This release builds a
HAL audio sink that reads `am_chipset_audio_output` and a Pi 4 device that
plays it. "Audio output must emerge from Paula hardware behavior" (§2170)
holds by construction: the sink reads ONLY the representation the model
produces, never a synthesised shortcut.

### F-AS2 — The HAL audio boundary is ADR-0008's deferred interface, audio half (§14.4, §6.3)

ADR-0008 registered an abstract HAL interface; R0436 fired it for VIDEO;
ADR-0029 D8 re-pointed the AUDIO half to "the release that gives audio a
physical output." That is this release. It proposes a HAL audio-sink
interface (an ADR), ratified not imposed (§6.3) — the one hard stop. The
interface mirrors ADR-0044's display sink: a sink the machine hands
samples to, implemented on the Pi 4, mockable on the host, off by default.

### F-AS3 — Mixing to stereo is this release's; per-channel stays upstream

ADR-0045 D5 left the two-channels-per-side sum to "the sink release."
This release sums ch0+ch3 → LEFT and ch1+ch2 → RIGHT (SRC-4, from the
representation's side map) into a stereo sample. It does NOT re-decide the
sides (ADR-0045 D4 forbids it) and does NOT pre-mix upstream.

### F-AS4 — What this release must NOT decide, and why (Exec §4.4, §A.3)

The elastic-audio ring buffer and its resampling control loop (§A.3), and
which physical clock the governor paces to (§4.4), are "decided by
measurement of what the Pi 4 audio path accepts" — a measurement that
cannot exist until audio reaches the DAC. This release is the instrument:
it delivers the mixed stereo stream to the device **free-running** (a
fixed model-rate tap, no resampling, no drift compensation), enough to
make Paula audible (§34.7) and to measure the audio path's real rate,
latency, and drift/underrun. The elastic mechanism is the next release's
and consumes this release's measurements. (This mirrors R0436's governor
deferral exactly.)

### F-AS5 — The delivery cadence is the ADR's central design question

Unlike a display line's natural per-scanline cadence, the audio stream
needs a chosen **tap rate**: the machine's per-channel outputs change at
each channel's own AUDxPER, but the sink must emit a regular stereo
sample. The ADR must decide the tap (e.g., a NULL-guarded per-CCK bus
hook that samples the mixed output every K colour clocks, K chosen so the
rate is at least the Amiga's fastest output ≈ 28 kHz to avoid tap
aliasing), stated as a decision, with proper rate-matching deferred to the
elastic release (§A.3). The buffer policy (a simple ring the device
drains) is named, not deferred — a device must have one — as R0436 named
its single-buffer policy.

### F-AS6 — What the corpus and datasheet do NOT settle here (A-v)

The exact Pi 4 audio device (PWM-to-jack vs I2S vs HDMI audio), its clock
divisor and sample format, and the achievable buffer depth/latency are the
board's to confirm at bring-up (F-AS0's VERIFY, Francesco's §34.5). The
historical audio filter (the "LED" low-pass, AHRM node00EE) stays with
Paula/the model, not this HAL release.

## Dependency analysis — model policy

The release adds a HAL boundary (ADR-0008's deferred audio interface) and
a bare-metal audio device, plus a thin machine-side mix+tap hand-off; no
`src/machine/` engine semantics change (the tap is a read of R0437's
accessor, like R0436's display hook read `am_chipset_display_line`). The
HAL-boundary ADR is genuinely new architecture (§6.3) → **Opus for Gates
2 and 3**, and its Gate 2 is the ADR-0008-audio-interface review.

## What the ADR must decide

D1 the HAL audio-sink interface (the type the machine hands a mixed stereo
sample/block to; the host mock; the Pi 4 device implementation); D2 the
call site + tap cadence (a NULL-guarded bus hook sampling the mixed output
at a chosen fixed rate; the mix ch0+ch3 / ch1+ch2 from
`am_chipset_audio_output`); D3 the free-running, un-resampled delivery
(F-AS4: elastic audio + the DAC-clock/governor deferred, with the deferral
named and its trigger the elastic release); D4 the ring-buffer/present
policy the device drains (named, not deferred); D5 the bring-up VERIFY
(the Pi 4 device, its rate/format/latency) as Francesco's Bare-Metal
Target Validation; D6 bounds and obligations (host mock tested; the model
and R0437's representation untouched; the audio path's cost/latency
measured; audibility demonstrated on hardware).

## The decisions that are Francesco's (surfaced now, per the explain-ratifications discipline)

Two, and they are why this stops at ratification:
1. **The HAL audio-sink interface shape** (§6.3, §14.4) — a HAL boundary,
   ratified not imposed. The ADR proposes the minimal sink (mirroring
   ADR-0044); Francesco ratifies or reshapes it.
2. **Confirming the deferral of elastic audio / the DAC-clock decision**
   (Exec §4.4, §A.3) — that the first audio release free-runs and the
   resampling/clock-sync waits for this release's own bring-up
   measurements. The alternative (deciding it now) is rejected as
   undecidable without the measurement this release produces; Francesco
   confirms that framing.

Everything else in the milestone — the elastic-audio resampling release,
the pacing governor, the input-latency path — is later releases, named
here so this release's scope is visibly the audio sink + device alone.
