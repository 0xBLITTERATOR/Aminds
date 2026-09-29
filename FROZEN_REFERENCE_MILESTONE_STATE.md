# FROZEN REFERENCE MILESTONE — Persistent State

**Read this file first.** It is the resumption point for the active
milestone. Non-normative: where this file and the Manifest, the Roadmap
or an ADR disagree, **they win** (§11.1) — fix this file.

**OPENED 2026-09-29 by Francesco's ratification of Manifest v2.0 and
Roadmap v2.0** (*"Ratifico tutti gli otto punti"*, to the question whether
*"Ok continuiamo"* was the ratification). It is the first milestone of
Roadmap v2.0 §9B. Predecessor: `PLATFORM_INPUT_MILESTONE_STATE.md`, closed
the same day *into* this milestone (Roadmap §9A) — **its register remains
the live register until this milestone's Gate 0 sweep dispositions every
row and carries the open ones here**; read it through this file.

## What to read, and in what order

1. `Aminds_Development_Manifest_v2.0.md` — in force. The sections this
   milestone rests on: §2.3.1–2.3.2 (the Frozen Reference and where it
   lives), §4.4 (determinism at the scanline), §4.5 and §7.3 (the priority
   orders, Performance third), §17.2–17.3 (the scanline as unit of
   execution; the Scanline Execution Principle), §17.6 (disclosed
   approximations), §17.8 (the Perceptual Oracle).
2. `Aminds_Strategic_Roadmap_v2.0.md` §9B *Frozen Reference* — the
   objective, its three steps, its acceptance. §9A is the v1.x history:
   the machine that becomes the Reference.
3. `docs/manifest_v2_0_covering_note.md` — the decision record (no
   separate ADR, at Francesco's choice): the eight ratified items, the
   three blind Gate 2 reviews, and his two answers of ratification day.
4. `docs/adr/` — the Reference's record, **standing as it is** (his ruling
   of 2026-09-29): ADR-0001–0061, ADR-0052 A2 refused, ADR-0059 A3
   ratified. The blanket *"respingo tutte le ADR"* of that morning is
   superseded.
5. `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md` and
   `docs/guides/GATE0_RESEARCH_PROTOCOL.md` — unchanged; every release of
   this milestone runs under the ordinary Gates.

## The objective, from the Roadmap

Roadmap v2.0 §9B: *"Close what is open, make the acceptance set run, then
name the Reference by commit and take from it everything the new machine
will be measured against — in that order."*

- **(1) Disposition.** At Gate 0, sweep **every release's own document**
  (the ledgers' status cells are stale in places) and disposition each
  release without a freeze block as frozen, abandoned or carried; dispose
  of the in-force ADRs that specify per-slot behaviour (ADR-0015,
  ADR-0016, ADR-0036 among them) as Reference-only or superseded. The
  ADR-refusal scope the step also named is **already closed** by
  Francesco's ruling above.
- **(2) Make the acceptance set run** on the cycle-exact machine, host and
  board, correcting it through ordinary releases until each title meets a
  stated criterion — for *State of the Art*, which has never run on any
  build, Francesco's judgement by eye and ear plus a stable board `ratio`
  trace, under the secondary evidence class he admitted. **Likely the
  milestone's dominant cost.**
- **(3) Name and copy.** Name the commit; copy the machine tree and
  headers whole into the Reference's own tree with its own build target
  (Manifest §2.3.2); then, on the named Reference, profile the acceptance
  set phase-anchored, **measure the highest blit-start rate per line in
  its heavy phases with `WaitBlit` between blits** — the number that
  decides Manifest §17.3's provisional blit-start choice (ratified item 4)
  — and export the golden output: every frame at VBLANK, the audio stream,
  the frame count at each stage of each title.

**Acceptance:** no open v1.x release; the Reference named by commit and
building from its own tree; the exporter; golden output for the three
titles; an input record-and-replay format and scripted disk changes; the
board `ratio` of each title — the baseline the scanline machine must beat.

## Standing constraints that bind every release here

- The Reference is the cycle-exact machine **as it stands**; a release
  under step (2) corrects a behaviour only against Authorized Technical
  Ground Truth (§4.3.1), under v1.x's own cycle-level rules, which remain
  the Reference's rules (Manifest §28.5, §31.4).
- The two 100 % benchmarks of 2026-09-21 (*il 100 % fisso sulla demo e il
  100 % fisso dopo la scrittura*) survive as the Reference's board
  baselines.
- Bare-metal validation on the Raspberry Pi 4 is Francesco's alone.
- The optimisation programme adopted 2026-09-24
  (`docs/research/optimisation_milestone_proposal.md`, O-1..O-7) was
  written for the cycle-exact machine; **it is not resumed for the
  Reference**, whose performance is a baseline to measure, not to improve
  (R0500, R0501 abandoned 2026-09-29). Its measurements remain facts.

## Release ledger

| release | scope | state |
|---|---|---|
| **R0502** | Step (1): the disposition sweep — every release document read, every release and every register row of the closed milestones dispositioned; the per-slot ADRs classified Reference-only or superseded | **TO OPEN** — next action |

## Register — the rows this milestone owns

**Carried by reference until R0502's sweep**: every row still open in
`PLATFORM_INPUT_MILESTONE_STATE.md` (which itself carries the earlier
milestones' open rows). Known open at opening, by name, so none is lost
before the sweep: **R0472** (joystick delivery path, Gate 3 done, Gate 4
never sat); **R-PT8** (parked: Gate 4 case F not run); **R-WB1** (parked:
Workbench's busy pointer after write-then-read); **R-HK1** (tracked build
trees, no live owner); **R-VID1** (the demo's intro pictures "dance");
**R-AUD1** (audio gaps at `ratio=100`, since attributed in part to the
demo's own material at `r0498-bench`); **R-PERF2**; the r0498 readings.

| item | class | disposition |
|---|---|---|
| **Ratified item 4 — when a blit starts — is PROVISIONAL** (Manifest §17.3): barrier start after `BLTSIZE`, capped at ≈ 1 blit/line for `WaitBlit` software, against a mid-line start with a per-blit acyclic wait | open decision | owner: Francesco; trigger: step (3)'s measurement of the acceptance set's peak blit-start rate per line — reported to him with the number, he decides |
| **Ratified item 6 — source rulings for SMP Substrate and GPU Presentation** (firmware core parking; Cortex-A72 TRM; GIC manual; V3D ground truth; Mesa-derived code) | open decision | owner: Francesco; trigger: the opening of each of those milestones — asked then, not before |
| **Ratified item 8 — "frozen" requires correcting the Reference until the acceptance set runs on it** | consequence | owner: this milestone; trigger: step (2)'s releases; each correction is a release against ground truth, never a convenience |
