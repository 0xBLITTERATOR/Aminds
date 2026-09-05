# ADR-0045 — Gate 2 / investigation history (moved from the ADR at Gate 5)

The ratified ADR-0045 carries clean decisions/alternatives/consequences;
the Gate 2 attempt trail and the deep investigation live here.

## Model and effort

Gates 0–3 ran on Opus (user `~/.claude/settings.json` `"model": "opus"`;
project `.claude/settings.json` — `permissions` only, no model pin), the
Gate 0 escalation for a genuinely new mechanism. Effort could not be
confirmed from either settings file (no `effortLevel` key); recorded as a
gap, not asserted.

## Ratification

Francesco ratified the ADR-0029 amendment **in advance** (2026-09-05,
"emendo, procedi" / "ratifica, procedi"), the amendment discharging
deferrals ADR-0029 had already pre-committed to the audio-output release.
The blind Gate 2 reviews below were run as quality gates, not consent
gates; the deep investigation confirmed no ADR-0029 arc-table amendment
was needed, so the work stayed inside the pre-ratified scope throughout.

## Gate 2 attempt 1 (blind Opus) — FAIL

`gate2_review_attempt1.md`. B-1: the draft multiplied by the raw AUDxVOL
register read continuously; the reviewer argued the DAC multiplies by a
volcntrld-latched volume and recommended modelling a value latch
(`aud_volcnt`). C1–C6 (recompute instants, reset, clamp==decode, golden
scope, blast radius, idle sample-and-hold). Remediation adopted the latch.

## Gate 2 attempt 2 (blind Opus) — FAIL

`gate2_review_attempt2.md`. B-2: the attempt-1 latch was placed on the
steady `011→010` arc with a fabricated "ADR-0029's table" citation (§6.4);
ADR-0029's normative table places `volcntrld` on the two entry arcs only.
The fabrication was struck. The underlying question — when is the volume
sampled for the DAC, given entry-arc-only volcntrld would freeze volume at
channel start yet Amiga volume envelopes work mid-playback — was routed to
the deep investigation. C7 (select the byte explicitly per arc instant,
not by reading `aud_state` mid-arc) recorded. All attempt-1 conditions
except the volume mechanism verified closed.

## Deep investigation (Fable) — volume cadence

`deep_investigation_volume_cadence.md`. Resolved against primary sources:
`volcntrld` reloads the volume **counter** (a 64-slot raster phase reset),
NOT the value; the DAC reads AUDxVOL **live** every ~64 CCK (AHRM node0017:
volume is a ones/zeros duty pattern; node00F2 distinguishes the volume
latch from the counter; node00E7 attach-mode tremolo and RKM Devices
node0035 `ADCMD_PERVOL` confirm mid-playback changes take effect ≤64 CCK
without DMA restart). Therefore ADR-0029's arc table is correct and needs
no amendment; ADR-0045 uses a **live register read**, drops the latch.
Emu68 has no Paula model (not applicable); WinUAE not consulted; Richter
and Åkesson corroborate as secondary sources.

## Gate 2 attempt 3 (blind Opus) — PASS WITH CONDITIONS

`gate2_review_attempt3.md`. Both prior blockers confirmed closed (no latch,
no false arc-table claim); every citation re-verified against the AHRM.
C1: D6 and Consequences had not been swept from the attempt-2 latch
vocabulary (`aud_volcnt`/`aud_output`) to the attempt-3 live-read
vocabulary — a blast-radius miss, fixed (a single `aud_outsample[4]` field
+ a live-volume accessor). No 4th attempt required. No ADR-0029 amendment.

## Gate 3 rule-14 notes (from `gate3_implementation_notes.md`)

- A CMake `verify`-chain echo string contained an apostrophe ("Paula's"),
  which `-E echo` fed to `/bin/sh` as an unterminated quote, aborting
  `verify` before the suite ran; reworded ("the Paula audio output
  representation"). No pre-existing echo uses an apostrophe.
- Three unused locals in the first suite draft removed before the first
  successful build (no behavioural effect).
