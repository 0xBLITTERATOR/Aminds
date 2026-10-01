# PERCEPTUAL ORACLE MILESTONE — Persistent State

> **CLOSED 2026-10-02 by Francesco** (*"Perceptual Oracle: chiuso, accettazione soddisfatta"*). Closed history, kept for precedent; not a resumption point. Its open rows — O-AUDIO-DMA and ε — are carried into the Scanline Skeleton's register, where they already stand.

**Read this file first.** It was the resumption point for the active
milestone while it ran. Non-normative: where this file and the Manifest, the Roadmap
or an ADR disagree, **they win** (§11.1) — fix this file.

**OPENED 2026-10-01 on Francesco's instruction** (*"Ok avvia milestone
successiva"*), the second milestone of Roadmap v2.0 §9B. Predecessor:
`FROZEN_REFERENCE_MILESTONE_STATE.md` — **still open on three items that
are Francesco's** (R0510's presentation decision and sitting; R0472's
joystick sitting; R-WB1) and on his acceptance that the set runs; its
steps (1)–(3) are complete and the Reference is named (`8aa205e5`, tag
`frozen-reference`, tree `reference/`). Its register stays the Reference's
residual register; read it through that file. Nothing of this milestone
touches the Reference.

## What to read, and in what order

1. `Aminds_Development_Manifest_v2.0.md` §17.8 (the Oracle: frames, audio,
   Progress, input), §17.3 (the Scanline Execution Principle and its error
   model — the source of every bound the Oracle derives), §17.6 (disclosed
   approximations), §4.4 (determinism at the scanline).
2. `Aminds_Strategic_Roadmap_v2.0.md` §9B *Perceptual Oracle*: the
   instrument built and **proved against builds it must fail**; acceptance:
   it fails every broken build, its tolerances are documented with their
   derivation, its verdict on the Reference against itself is the trivial
   pass.
3. `golden/` and `tools/refexport` (R0508, R0512): the Reference's output
   the Oracle reads — today per-field hashes; the Oracle's frame rule needs
   rows, so the exporter grows under this milestone.
4. `docs/adr/` — the Reference's record stands; the Oracle is an
   instrument, not machine architecture, and takes no ADR unless a release
   finds it needs one (§6.3 applies to its formats only insofar as the
   scanline machine must produce them).
5. `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md` — Gates and the model policy.

## The objective, from the Roadmap

*"The comparison instrument Manifest §17.8 defines, built and proved."*
- **Audio**: the DMA stream exactly where exact; the output stream
  spectrally over 20 ms windows within a decibel tolerance **derived** from a
  stated basis — the Reference's *board* run-to-run resampling variation
  (measured, non-zero) or a stated psychoacoustic floor — never from a
  number that makes a test pass.
- **Frames**: rows exact, except within one line of an estimated-position
  event where a displacement inside its error bound explains the
  difference, with a per-frame cap — the local, event-bound translation of
  "±1 scanline".
- **Progress**: per stage, drift bounded by stage length for frame-locked
  titles; reachability plus quiescent-frame identity for Workbench.
- **Input**: recorded and replayed at scanline grain, at the barrier, in
  both machines (R0508's script is the format).
- **Proof**: deliberately broken builds — a shifted palette, a dropped
  line, a detuned channel, a stage reached a frame early — each of which the
  Oracle must fail; the Reference against itself proves only that it runs.

## Standing constraints that bind every release here

- The Reference (`reference/`) is never edited here; the exporter may grow
  (it is a tool) but its golden manifests are regenerated only by a
  Reference-correcting release.
- Every tolerance and cap carries its derivation in the release document
  and in the Oracle's own output; a number without a derivation is a
  defect (Manifest §7.2).
- A broken build is a *build* — a fault injected into the machine's output
  path at compile time and named — not a hand-edited golden file.
- The acceptance set is the three titles; the Oracle's inputs for the new
  machine do not exist yet (the Scanline Skeleton is the next milestone), so
  this milestone proves the Oracle on the Reference and on its broken builds.

## Acceptance, checked 2026-10-01 after R0515

Roadmap §9B: *"the Oracle fails every broken build; its tolerances are
documented with their derivation from §17.3's error model; its verdict on
the Reference against itself is the trivial pass that proves only that it
runs."*

| clause | state |
|---|---|
| fails every broken build | **met** — palette shift (frames), dropped line (frames, Progress), detuned stream (audio, exact and spectral), one field early (Progress at ε = 0; frames at drift 0): `releases/R051{3,4,5}_*/docs/evidence/` |
| tolerances documented with their derivation | **met** — the frame rule's span and cap from §17.3's placement of estimated events (R0513 spec); the audio tolerance 1.0 dB from the level JND with the board's resampling variation two orders inside it, floor −60 dBFS (R0514 spec); the Progress bound ceil(ε·L) with ε the compared machine's stated error, 0 for the Reference (R0515 spec) |
| the Reference against itself: the trivial pass | **met** — frames 2,600 exact, audio exact and 0 dB, four stages at drift 0 |

What the milestone leaves to the next: **ε** (the Scanline Skeleton derives
it with its design and states it before its first verdict); the compared
machine's **event traces** (`F field line bound`, `A field line`), which the
Skeleton's exporter must emit; **O-AUDIO-DMA**; and the Oracle on the board
(§17.8's per-field hash stream over the UART), which belongs to the
Skeleton's board release. **The milestone is complete on its own acceptance;
Francesco's word closes it.**

## Release ledger

| release | scope | state |
|---|---|---|
| **R0513** | The Oracle, frames: AMROWS1 per-row streams from the exporter, the event-bound rule with its span and cap derived from §17.3, `oracle frames`; four broken builds of the exporter (`RX_FAULT` 1–4). Verdicts: Reference vs itself PASS; palette shift, dropped line, one-field-early all FAIL; detune untouched by frames | **FROZEN 2026-10-01** — verify 29,710/0. Carried to R0515: the drift must be bounded by Progress, never free |

| **R0514** | The Oracle, audio: exact up to the one-line latency of declared CPU writes; spectral per field in 1/12-octave bands within 1.0 dB (psychoacoustic JND, the board's resampling variation two orders inside it); `oracle audio`. Verdicts: Reference vs itself PASS; the 1 % slow build FAIL (every field with sound: 1,140 exact failures, 1,067 spectral, worst band 38 dB); palette shift untouched | **FROZEN 2026-10-01** — verify 29,718/0. Residual O-AUDIO-DMA |

| **R0515** | The Oracle, Progress and the whole verdict: anchors found by row identity, drift per stage against ceil(ε·L) with ε the compared machine's stated error (0 for the Reference), reachability, Workbench quiescence, the frame rule per stage at the measured drift with early-start fields reported as lost; `oracle progress`. Verdicts: Reference vs itself PASS; one-field-early FAIL; dropped line FAIL (no anchor found) | **FROZEN 2026-10-01** — verify 29,727/0. O-DRIFT closed |

## Register — the rows this milestone owns

| item | state | owner / trigger |
|---|---|---|
| **O-DRIFT** — a frame Oracle with a free drift accepts a stage reached a field early (R0513 Gate 4, `RX_FAULT=4` at drift −1) | **CLOSED by R0515** — the drift is measured at each anchor against ceil(ε·L) and judged before it pairs anything | — |
| **O-AUDIO-DMA** — §17.8's exact comparison is applied to the Reference's mixed output stream, not to the four channels' DMA streams, which the frozen tree does not expose | open | owner: the Scanline Skeleton milestone; trigger: the new machine's own trace exposes channel streams, and the Reference's can be read without editing it (a sink over `aud_*` state) — then compare channel by channel |
