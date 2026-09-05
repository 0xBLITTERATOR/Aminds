# R0437 — Platform Output: Paula's audio output representation

**Status:** **FROZEN (Gate 5), 2026-09-05.** Gates 0–5 complete. ADR-0045
ratified by Francesco and implemented per D1–D6; merged to main. Host
`verify` **28,636 / 0** (baseline 28,608 + 28 new; every ADR-0029 audio
observable byte-identical). No HAL boundary / no Pi 4 audio device (D5) —
no bare-metal step for this release. Clean ADR text; attempt +
investigation trail in `docs/adr_history.md`. Validation:
`tests/host/validation_report.md`. **Milestone:** Platform Output
(Roadmap v1.4), the "heard" half after R0436's "seen" half. **ADR:**
ADR-0045 (the DAC path: penhi byte selection, volume, stereo sides),
amending ADR-0029 in place. **Model policy:** Opus for Gates 2 and 3 (new
mechanism). Gate 0 record: `docs/research_gate0.md`.

## Objective

Complete Paula's deferred DAC read-out (ADR-0029's stored-not-consumed
bundle): select the `penhi` byte of the loaded output word as an 8-bit
signed sample, apply the 6-bit volume (0..64, linear), and expose the
four channels' current signed samples with their stereo sides — the
machine-side audio output representation, the audio analogue of
`am_chipset_display_line`.

## Scope

IN: the byte selection; the volume multiply; the per-channel `aud_output`
field; the `am_chipset_audio_output` accessor; the SRC-4 stereo map; the
ADR-0029 annotation; a golden of the representation; the volume-boundary
and stereo assertions.

## Exclusions

Any HAL audio boundary or Pi 4 audio device (the next release); mixing/
summing per side; audio pacing / elastic audio / the two-clocks decision
(Exec §4.4, §A.3); the low-pass filter (node00EE); the direct non-DMA
path (node00EF); any change to ADR-0029's arcs, counters, interrupts,
attach delivery or DMA.

## Constraints

§7.3 (Historical Fidelity resolves the SRC-4 web-vs-hardware conflict),
§6.4, §7.2, §6.5; determinism; the four audio suites, their goldens and
R0432's `aud_quiet` gate unchanged and green (the read-out is additive
and state-neutral).

## Completion criteria

Gate 0 (complete); ADR-0045 drafted, blind-reviewed, ratified (in
advance); Gate 3 within bounds with the golden from the completed engine;
Gate 4 green (volume boundaries, stereo map, determinism, existing suites
byte-identical); Gate 5 freeze.

## Machine configuration baseline (Manifest §10.2)

Unchanged.

## Gate plan

- **Gate 0 (2026-09-05, complete):** `docs/research_gate0.md`; AHRM Ch.5
  swept and cited; SRC-4 conflict resolved.
- **Gate 1 (2026-09-05, complete):** ADR-0045 drafted; amends ADR-0029.
- **Ratification (2026-09-05):** Francesco ratified the ADR-0029
  amendment in advance ("emendo/ratifica, procedi").
- **Gate 2:** blind Opus review (quality gate); remediate.
- **Gate 3:** Opus implementation on a release branch; golden first.
- **Gate 4:** independent verify; obligations mapped.
- **Gate 5:** freeze; clean ADR text; `docs/adr_history.md`; state file.
