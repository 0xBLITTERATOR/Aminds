# R0438 — Platform Output: the HAL audio sink + Pi 4 audio

**Status:** **FROZEN (Gate 5), 2026-09-05.** Gates 0–5 complete. ADR-0046
ratified by Francesco (post-Gate-2, seven conditions + R1–R3) and
implemented per D1–D6; merged to main. Host `verify` **28,684 / 0**
(baseline 28,636 + 48; every prior check byte-identical). Cross build
green. The Pi 4 PWM audio device is built, not hardware-validated — the
bring-up + audio-path cost measurement are Francesco's (§34.5), owed with
the R0436 framebuffer cost for RTF-3 (R3). Clean ADR text; trail in
`docs/adr_history.md`. Validation: `tests/host/validation_report.md`.
Original Gate-1 status follows.
**Milestone:** Platform Output (Roadmap v1.4), the "heard" half's physical
output, after R0437 built the machine-side representation. **ADR:**
ADR-0046 (a HAL audio-sink boundary — ADR-0008's deferred audio interface,
§14.4/§6.3), mirroring ADR-0044. **Ratification is a hard stop** (a new
HAL boundary, NOT pre-authorised). **Model policy:** Opus for Gates 2 and
3 (a new HAL boundary). Gate 0 record: `docs/research_gate0.md`.

## Objective

Give `am_chipset_audio_output` (R0437) its first physical consumer: a HAL
audio sink the machine hands a mixed stereo sample to (ch0+ch3 → LEFT,
ch1+ch2 → RIGHT), and a Pi 4 audio device that plays it — free-running,
with elastic audio and the DAC-clock/governor deferred. Discharges the
AUDIO half of ADR-0008.

## Scope

IN: the HAL audio-sink interface; the NULL-guarded bus-hook tap that mixes
and samples the output at a chosen fixed rate; the ring/present buffer the
device drains; the Pi 4 audio device (built, not hardware-validated); the
host mock; ADR-0008 annotation (audio half discharged).

## Exclusions

Elastic audio / resampling (§A.3) and the two-physical-clocks / DAC-clock
governor (Exec §4.4) — the next release; re-deciding the stereo sides
(ADR-0045 D4) or the per-channel representation (R0437); the Paula "LED"
low-pass filter (node00EE); input latency (the latency annex).

## Constraints

§21.4 (preserve the Paula→DMA→buffering→output relationship; add no timing
that changes the machine experience), §14.4/§6.3 (the HAL boundary is
proposed and ratified, not imposed), §6.5 (the model and R0437's
representation untouched — the tap is a read), §34.5/§34.7 (bare-metal
validation and observability). Every existing suite byte-identical (the
sink is off by default).

## Completion criteria

Gate 0 (complete); ADR-0046 proposed, blind-reviewed, ratified (the hard
stop); Gate 3 within bounds; Gate 4 host mock green; Gate 5 freeze; the
bare-metal audio bring-up and its measurements are Francesco's (§34.5).

## Machine configuration baseline (Manifest §10.2)

Unchanged.

## Gate plan

- **Gate 0 (2026-09-05, complete):** `docs/research_gate0.md`.
- **Gate 1 (2026-09-05, in progress):** ADR-0046 drafted.
- **Gate 2:** blind Opus architecture review (the ADR-0008 audio interface).
- **Ratification pause — Francesco (§6.3): the HAL audio-sink boundary and
  the elastic-audio deferral. THE HARD STOP.**
- **Gate 3/4:** the interface, the mock, the mix+tap, the Pi 4 device;
  host mock green.
- **Gate 5:** freeze; the bring-up hand-off to Francesco.
