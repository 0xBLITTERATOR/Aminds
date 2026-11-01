# FROZEN REFERENCE MILESTONE — Persistent State

> **CLOSED 2026-10-02 by Francesco** (*"Frozen Reference: chiuso, accettazione soddisfatta"*). Closed history, kept for precedent; not a resumption point. Its open rows — R0510 (Platform Output, decision and sitting), R0472 (joystick sitting), R-PT8, R-WB1, `docs/adr/REFERENCE_SCOPE.md`, R-BL-IDLE and the rest of the Reference's residual register — are **carried**: owners and triggers unchanged, read from here, listed again in the Scanline Skeleton's register under *carried from the Reference*.

**Read this file first.** It was the resumption point for the active
milestone while it ran. Non-normative: where this file and the Manifest, the Roadmap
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
| **R0502** | Step (1): the disposition sweep — every release document read and dispositioned; the per-slot ADRs classified | **FROZEN 2026-09-29** (Gate 5). 501 folders read by `tests/host/sweep_release_status.sh`; 18 lacked a disposition: five stale status lines annotated (R0354, R0405, R0421, R0457, R0460), ten freeze blocks written on recorded evidence (R0477, R0478, R0481–R0484, R0495–R0498 — the last three declared frozen 2026-09-24 in commit `d077e3a4` but never in their documents), two Release Documents that did not exist written (R0415 research record; **R0480, a shipped and board-validated release with no document at all**), R0481 and R0484 now record benchmark 1 as missed. **R0472 carried open** (`carried.txt`). `docs/adr/REFERENCE_SCOPE.md` PROPOSED: none superseded, ten Reference-only, the rest carried — one ratification item |
| **R0504** | Step (2), *State of the Art*: the LINE-mode D write follows USEC (C-BL23), ratified 2026-09-29 in the release document; dancers on host and board; board baseline recorded (`ratio` 88–110, audio `late` saturating in the heavy scenes) | **FROZEN 2026-09-30** on Francesco's instruction; the pastel-scene defect it exposed is R0505 |
| **R0505** | Step (2), part 2: the Copper's SKIP compares three cycles after IR2 (C-CP-A2), ratified 2026-09-30; pastel scenes drawn on host and board | **FROZEN 2026-09-30** — Francesco: *"non ci sono più le schermate piene di rumore"*; his remaining observations (fingers, t≈170–175, the dancer after the music) are R0506's Gate 0 |
| **R0506** | Step (2), part 3: the 68000 takes the first open memory slot of either parity (ADR-0015 D4 amended in place; F-6/H-3 re-read as the uncontended allocation; C-BL22 a special case). Ratified 2026-09-30 (*"Ok T506"*), recorded in the release document. 25 assertions in 11 files re-derived, 5 Denise goldens re-frozen; verify 29,677/0 | **FROZEN 2026-10-01** — board: end page at frame 12,770 with the music's end (vAmiga ≈ 12,750), yellow screen short (*"Ok schermata gialla e fine musica con video"*). His remaining artefacts (hands scene, final scenes) are R0507 |
| **R0507** | Step (2), part 4: the blitter's idle cycles (C-BL1) — the comb between the fingers of the opening hands scene is 29 dropped animation steps, the step handler at 2.25 frames because the 68000 is locked out during clears and fills. Cross-checks give the CPU those cycles; an experiment with their two rules removed the comb but ran the demo 4–5.6 s early against the board and vAmiga | **RELEASE CLOSED 2026-10-01 at Gate 0, no change** — Francesco: no real A500; **Amiberry in cycle-exact 1× shows the same comb**. C-BL1/C-BL19 stand; residual R-BL-IDLE below. Open question to him: do the final scenes and the end page/music look the same in Amiberry cycle-exact? |
| **R0508** | Step (3): the golden-output exporter — `tools/refexport` (manifest of per-field frame and audio hashes, input script with field:line grain, declared stage anchors, optional raw frames and audio), its suite (17/0), and the golden output of the three titles in `golden/` (12,800 / 12,000 / 6,000 fields on the R0506 machine) | **FROZEN 2026-10-01** — verify 29,694/0. Step (3) still owes: the blit-start number (measured, `docs/research/blit_start_rate/`), the phase-anchored profile, the naming of the commit and the copy of the tree (Manifest §2.3.2) — the last two after step (2) is closed by Francesco |
| **R0509** | Step (2): the artefacts Francesco still sees along *State of the Art*. His correction: not the sawtooth figures (the demo's own `exg`, drawn alike by vAmiga) but random horizontal lines and zone flicker at 0:35–0:38, 0:56–1:03, 2:42. Host: the machine's fields there are whole, progressive, never alternating — the artefacts are the board's presentation: the flip not synchronised to the HDMI vertical blank (ADR-0052 D2, "residual tear by design") and the 50-on-60 Hz beat (M1; `config.txt` pins no mode) | **CLOSED at Gate 0 2026-10-01 into R0510** — no machine defect |
| **R0510** | Platform Output: present at the display's vertical blank and scan out at 50 Hz — the two refinements ADR-0052 D2/M1 named and left; the Reference machine untouched | **GATE 0 — DECISION FRANCESCO'S** (refines two ratified presentation conventions; needs his monitor's 50 Hz and a sitting) |
| **R0511** | Step (3): **the Frozen Reference named — commit `8aa205e5`, tag `frozen-reference`** — and copied byte for byte into `reference/` (28 files, `MANIFEST.sha256`), built by its own target `aminds_reference`; the exporter links it, so `golden/` is the Reference's by construction; `tests/check_reference_frozen.sh` in `verify` fails on any drift | **FROZEN 2026-10-01** — verify 29,694/0 after two repairs recorded in the release document (an unquoted echo; the Denise structure scan scoped to the model tree). Step (3) still owes the phase-anchored profile; the board `ratio` baselines per title stand from the sittings of 2026-09-21 and 2026-10-01 |
| **R0512** | Step (3): the acceptance set profiled phase-anchored on the named Reference — `refexport --profile`, `golden/<title>/profile_host.txt`: host 16.6–19.9 % of real time, heaviest stages the blitter scenes at 20–21 %, spread between stages 1.8× | **FROZEN 2026-10-01** — suite 20/0; a contended-host figure, the board `ratio` remains the baseline. **Step (3) complete.** The milestone's acceptance list: no open v1.x release (R0472 carried, Francesco's); the Reference named and building from its own tree (R0511); the exporter, the golden output, record-and-replay and scripted disk changes (R0508); the board `ratio` of each title (sittings of 2026-09-21 and 2026-10-01). **Closure is Francesco's**: his dispositions of R0472, R-WB1 and R0510, and his acceptance that the set runs |
| **R0503** | R-HK1: the twelve tracked build trees (`build-a3-*`, `build-chk-*`, `build-rpi4-*`, ≈ 2,600 files) untracked — `git rm -r --cached`, the working trees left on disk, `.gitignore` made to hold — so the Reference's tree is copied without them | **FROZEN 2026-09-29** — index-only removal: 2,589 tracked files → 0 under `build-*`, the twelve working trees still on disk, `.gitignore` unchanged; nothing else in the status. The research images stay, a separate decision R-HK1 already separated |

## Register — the rows this milestone owns

**The Platform Input register** (`PLATFORM_INPUT_MILESTONE_STATE.md`, which
carries every earlier milestone's open rows) **is, from R0502, the
Reference's residual register**: its conventions, disclosures, invariants and
findings stand unchanged and in place, owners and triggers as written; a
trigger that fires opens a step-(2) release against ground truth. Its
*action* rows were read one by one at R0502 and are dispositioned here; no
row was deleted there.

| item | class | disposition |
|---|---|---|
| **R0472 — the joystick's delivery path, Gate 3 done 2026-09-19, Gate 4 never sat** | open release, carried | owner: **Francesco** — one board sitting with a USB gamepad on the Pico (the criteria are in the release document); or his decision to abandon it (code stays, identifier retired). Trigger: any step-(2) sitting. **Blocks the naming of the Reference** (Roadmap §9B: no open v1.x release) — *(2026-10-08, Independent Components' closure audit: **R0472 FROZEN 2026-10-03**, board acceptance met in sitting 3; `SCANLINE_SKELETON_MILESTONE_STATE.md:136`)* |
| **R-PT8 — R0471 Gate 4 case F unrun** (keyboard presence surviving the mouse's detach) | criterion unrun, carried | owner: **Francesco**; trigger: a powered USB hub, or any sitting with keyboard and mouse together. Does not block the Reference: the host test is the evidence, the bench case the corroboration |
| **R-WB1 — Workbench's busy pointer stays up after write-then-read on the board** | finding, carried | owner: **Francesco** — five status lines with the pointer up, from `r0483-bench` or later, and whether it appeared after the first write or after all. Trigger: that capture. Under v2.0 it is also an **acceptance-set question**: *Workbench 1.3*'s reachability-plus-quiescence (Manifest §17.8) will meet it at step (2)· **Current status (2026-10-07), kept in `INDEPENDENT_COMPONENTS_MILESTONE_STATE.md` (R-WB1, R-WB1-BOARD):** a write-then-reboot hang was reproduced on the host (2026-10-05, both machines), its cause found and fixed by R0530 on both machines including this Reference (`frozen-reference-r0530`); board confirmation owed as **R-WB1-BOARD** — *(2026-10-08: the write-then-reboot hang was closed by R0530, on the host 2026-10-06 and on the board at the 2026-10-07 sitting (R-WB1-BOARD); whether this busy-pointer finding is the same one is Francesco's to say — `INDEPENDENT_COMPONENTS_MILESTONE_STATE.md` closure audit, group F)* |
| **§7.2's GO — the guest raster shear, board half** (R0465 discharged the host half 2026-09-17) | criterion, board half owed | owner: **Francesco**; trigger: the first step-(2) sitting that boots Workbench — the shear is visible or it is not |
| **Which controller port the mouse occupies** (R0471 Gate 0) | convention, carried | owner: **Francesco** for the convention; trigger: an RKRM or `gameport.device` autodoc entering the corpus, or original-hardware evidence |
| **R-HK1 — the tracked build trees** | housekeeping, **DISCHARGED** | R0503, frozen 2026-09-29 |
| **R-PERF2 — the governor's lag** (the −1.34 s lead across the demo's heavy phase, repaid at `ratio` 118/113) | measurement, **closed as a decision** | ADR-0052 A2 was REFUSED 2026-09-29; R0501 abandoned; the governor behaves as A2.5's alternative (A), *leave it*. Under v2.0 the Reference's pacing is a baseline to record, not to improve; the measurement stays in the register as a fact |
| **R-AUD1 — the demo's audio** | closed in its demo line; **one disclosure open** | gaps: gone (R0496); crackle: the filter (R0498) and the demo's own material (`r0498-bench`). **Open:** the Workbench-idle late fields of the first reading (input-side work per field, not instrumented) — owner: the Reference's register; trigger: a step-(2) Workbench sitting that shows late fields |
| **R-VID1 — the intro pictures "dance"** | closed | answered 2026-09-23 on the board (*"il video non balla più"*), R0488 frozen |
| **R0499-OQ1 — the three points** | closed | discharged 2026-09-24: +15.1 % guest `steps` in the heavy phase under ADR-0036 A2 — the price of correctness |
| **R-DEMO1 / R-DEMO2 — demos stop at their first screen; node0195** | closed | R0476 (ADR-0031 A2, ratified 2026-09-21): the first Amiga demo ran on Aminds |
| **R-KB3 — `/KBRST` asserted and nobody listens** | closed | R0475 (frozen 2026-09-21) gave the line its consumer |
| **The refusal of 2026-09-29, scope paused** | closed | Francesco's ruling the same day: the record stands as it is; A2 refused, A3 ratified, R0500/R0501 abandoned, every other ADR untouched |
| **The optimisation programme of 2026-09-24 (O-1..O-7)** | closed as a programme | written for the cycle-exact machine; not resumed for the Reference (its performance is a baseline). Its measurements (R0500's `workbench_profile.md`, `demo_reprofile.md`, `oq1_discharge.md`) remain facts the SMP Substrate milestone will cite |
| **`docs/adr/REFERENCE_SCOPE.md`** | PROPOSED | owner: **Francesco** — ratify as guidance, or move rows. Trigger: the Scanline Skeleton milestone cannot open its first ADR without it |
| **R-BL-IDLE** (R0507) — whether the 68000 may use the blitter's unused template cycles under BLTPRI (C-BL1 says no) and whether fill mode with D and without C costs one more cycle per word (C-BL19 says no; WinUAE and vAmiga say yes, citing a 1985 AHRM errata outside the corpus) | **Rule-1 half (C-BL1) CLOSED 2026-11-01 by R0549** (ADR-0036 Amendment A3, base plus patch, tag `frozen-reference-r0549`): its trigger fired (an A500 on camera, video 6LQZejQ3t54, no comb in the hands scene); a step that moves no word claims no slot; confirmed at R0549's board sitting ("fantasmi: no"). **Rule-2 half (C-BL19): HELD**, as below. *(Text as it stood before R0549:)* HELD — the Reference's balance reproduces WinUAE cycle-exact's visible outcome and the board's end frame; a real-hardware video (A500 + ACA500+, caveat recorded in R0507) shows the music ending moments before the end page, which excludes the experiment's pacing | owner: the Reference. Trigger: a primary statement on either point (the errata, if admitted), or an observation on original hardware of the opening hands scene. Experiment and measurements: `releases/R0507_Blitter_Idle_Cycles/` |
| **Ratified item 4 — when a blit starts — is PROVISIONAL** (Manifest §17.3): barrier start after `BLTSIZE`, capped at ≈ 1 blit/line for `WaitBlit` software, against a mid-line start with a per-blit acyclic wait | open decision | owner: Francesco; trigger: step (3)'s measurement of the acceptance set's peak blit-start rate per line — reported to him with the number, he decides |
| **Ratified item 6 — source rulings for SMP Substrate and GPU Presentation** (firmware core parking; Cortex-A72 TRM; GIC manual; V3D ground truth; Mesa-derived code) | open decision | owner: Francesco; trigger: the opening of each of those milestones — asked then, not before |
| **Ratified item 8 — "frozen" requires correcting the Reference until the acceptance set runs on it** | consequence | owner: this milestone; trigger: step (2)'s releases; each correction is a release against ground truth, never a convenience |
