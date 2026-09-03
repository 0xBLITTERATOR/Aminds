# R0427 — Denise: playfield serializer, colour, and the Display Representation

**Status:** **FROZEN (Gate 5), 2026-09-03.** Gates 0–5 complete. The
playfield serializer, the colour table and the machine's Display
Representation are implemented per ADR-0037 D1–D7, merged to main at
edda771, and full verify is green (27,801 assertions, 0 failures;
`test_denise_playfield` 154 checks + `check_denise_structure.sh`). Host-
side only; no bare-metal step. Gate 3 departure D-1 (a sixth witness
site) and renderings R-1–R-4 are annotated in the ratified ADR in place
(rule 14). ADR-0037 ratified 2026-09-03 ("Continua"). **Date opened:**
2026-09-03. Written at kickoff.
**Milestone:** Custom Chipset. **ADR:** a new ADR is expected (see
§Architecture) — proposed at Gate 1, blind-reviewed at Gate 2, ratified
by Francesco before any implementation (Manifest §4.1, §6.3). **Model
policy:** to be decided once by Gate 0's dependency analysis; the
expectation is genuinely new architecture (the first pixel-producing
participant, the machine's first Display Representation, and the
publication-boundary question Exec Architecture v1.4 §18.3 assigns to
this Gate 2), hence Opus for Gates 2 and 3. **Ground truth:** AHRM
chapter 3 (Playfield Hardware) in full, the colour/priority/collision
nodes of chapter 4 and chapter 7, Appendix A/B register nodes, every
figure reachable from them opened as an image (Gate 0 protocol
A-iv-quater); the RKRM only for corroboration, never for a hardware
fact; Emu68/WinUAE are not sources.

## Objective

Make the reconstructed machine determine what Denise puts on the
screen: for every pixel clock of every scan line, the colour value the
video generation logic emits, derived from the bitplane data Agnus's DMA
(or the CPU) has placed in BPLxDAT, the horizontal display window, the
playfield scroll registers, the display mode bits and the colour
palette — and keep that result inside the machine as its **Display
Representation** (Manifest §21.3: *Virtual Amiga Video State → Display
Representation → Platform Output Layer → Physical Display*), where
host-side tests read it per line and the future Platform Output layer
will consume it. Manifest §19.3: *"Video output must originate from
the recreated Denise behavior."*

## The Denise phase, and this release's cut

Denise is a phase of several releases, not one. R0412's F-SP11 deferral
bundle fixed a **partial order that this Gate 0 inherits as a
constraint**: the serializer/merge comes FIRST (bitplane parallel-to-
serial; the sprite serializers and comparators consuming the stored
`spr_armed`/HSTART/SPRxDATA/DATB); priority (fixed plus PF2PRI) and
collisions (CLXCON/CLXDAT) come after, each consuming both serializers'
per-pixel presence and mutually independent; colours and ATT
interpretation travel with the serializer; the DMA-off bar is the
serializer plus CC-20's gate-off freeze. The exact release cut is Gate
0's decision; the kickoff proposal is:

- **R0427 (this release):** the PLAYFIELD serializer — bitplanes to
  pixels, both resolutions, both playfields, the horizontal display
  window, BPLCON1 scroll, EHB and HAM colour modes if the corpus
  places them in OCS Denise, the 32 colour registers and the colour
  lookup, the border, the playfield's own no-data behaviour (C-DN5;
  node00BE's DMA-off vertical bar is a SPRITE fact and R0428's — Gate 0
  F-DN17) — and the Display Representation itself. Sprite pixels are NOT merged in this release: the
  representation shows the playfield alone, which is exactly what a
  machine with no sprites armed displays.
- **R0428 (next):** the sprite serializers and comparators, attached
  sprites, sprite/playfield priority (BPLCON2), and the merge into the
  representation.
- **R0429:** collisions (CLXCON/CLXDAT), both serializers' presence.
- **Interlace timing** (LACE, LOF, I-6 — the 312/313-line alternation
  that is Agnus's frame length as much as Denise's field) is its own
  release inside the phase; Gate 0 places it.

## Scope (R0427)

IN: BPLCON1 ($102) and BPLCON2 ($104) as live registers (BPLCON2's
sprite-priority fields stored for R0428); COLOR00–COLOR31
($180–$1BE); the horizontal halves of DIWSTRT/DIWSTOP finally consumed;
BPLCON0's HIRES, BPU, HOMOD, DBLPF (and COLOR/GAUD/ERSY as the corpus
says — stored or consumed) consumed by Denise; the six BPLxDAT latches
consumed (the BPL1DAT-triggered parallel load, if that is what the
corpus says); the per-line Display Representation and its access
interface for tests and for the future HAL; the `$DFF180` witness
in `test_agnus_skeleton.c` retired to the permanent-witness convention
(register row "The $DFF180 witness").

## Exclusions

- **Sprites' video semantics, priority, collisions** — R0428/R0429
  (the partial order above).
- **Interlace timing / LOF / I-6** — its own release; LACE stays
  stored-not-consumed here unless Gate 0 finds a Denise-side effect
  that cannot be separated.
- **Light pen** (LPEN/VPOSR latch) — Francesco's row, no pen device in
  the reference configuration.
- **Genlock** (ERSY, the ZD/COLOR_ON output pin) — no genlock in the
  reference configuration; bits stored, effects recorded, not modelled
  beyond what the corpus makes register-visible.
- **ECS/AGA** (BPLCON3, 64-colour/AGA palettes, super-hires, VARBEAM) —
  Roadmap §12.
- **Physical video output, scaling, HDMI, the VideoCore framebuffer** —
  the Platform Output milestone (Roadmap v1.4). This release makes the
  machine's video state observable on the host; it does not put it on
  a screen. *Named for Francesco:* the Roadmap records that "if
  Denise's validation cannot wait, an explicit framebuffer release
  inside Custom Chipset, placed before Denise, is the alternative —
  Francesco's call." This release proceeds on host-side white-box
  validation of the Display Representation, which Manifest §34.4
  admits (deterministic subsystem logic, state transitions); the
  physical-display validation of §34.5 waits for Platform Output.
- **Bare-metal target validation** — none in this release.

## Constraints

- Manifest §7.3 priority order; §6.4 No Fabricated Knowledge — every
  pixel rule traces to a chapter-3 sentence, figure or worked example;
  §7.2 No Magic; §6.5 Smallest Correct Change (no refactor of the
  bitplane engine; Denise CONSUMES what Agnus fetched).
- Exec Architecture v1.4 §18.3 / Annex Reactivity §A.1: the
  publication boundary is **Gate 2's decision, with the register-level
  facts verified at Gate 0** — in particular which effects are
  machine-visible (collisions, priority) and which registers take
  effect mid-line (Copper COLOR writes, BPLCON1 scroll). Gate 0 must
  source those facts; it must not decide the boundary.
- Determinism: the Display Representation is part of `am_machine_t`
  (scalars/arrays, no allocation), so the memcmp determinism suites
  cover it; its size is bounded and stated.
- C-15-style invariance: with no display DMA and no colour writes, the
  existing suites stay green and byte-identical.

## Expected behaviour (to be sharpened by Gate 0)

A program that sets up a bitplane display in the manual's own examples
(the chapter-3 worked examples and listings) produces, in the Display
Representation, the pixels the manual describes: the correct colour
index per pixel from the bitplane bits, the border where the display
window is closed, the scroll offset BPLCON1 specifies, hires at twice
the pixel rate, EHB's half-brightness colours, HAM's modify rules, dual
playfield's two-playfield composition, and the last-fetched data
repeated when bitplane DMA stops.

## Completion criteria

1. Gate 0 record complete under the two-family protocol; the release
   cut and the model policy decided in it.
2. ADR proposed (Gate 1), blind-reviewed (Gate 2), ratified.
3. Gate 3 within the ADR's bounds; Gate 4 with every obligation
   tested on the Display Representation; full verify green with the
   pre-R0427 suite unchanged.
4. Gate 5 freeze, register rows with owners and triggers, push.

## Machine configuration baseline (Manifest §10.2)

Unchanged: 512 KB chip RAM, 512 KB slow RAM at $C00000, no fast RAM,
Kickstart 1.3 target; PAL, OCS Agnus 8371, **OCS Denise 8362** (the
A500's; the corpus is checked for which Denise features are ECS-only).

## Gate plan

- **Gate 0 (2026-09-03, complete):** `docs/research_gate0.md` — 271
  body-text hits of 745 dispositioned, chapter 3 in full, four image
  figures opened (3-12, 3-23, 3-24, and 7-2 after Gate 2's B1),
  F-DN1–F-DN17, C-DN1–C-DN9, the release cut, Opus for Gates 2–3.
- **Gate 1 (2026-09-03, complete):** ADR-0037 drafted.
- **Gate 2 (2026-09-03, in progress):** attempt 1 blind Opus — FAIL
  with bounded remediation (B1 the figure inventory; B2 the $180 witness
  blast radius; B3 the lores sixteenth-pixel wording; B4 the lores
  listing's NTSC window and the hires listing's derived property; C1–C8),
  the Exec §18.3 boundary DECIDED: option (b); all applied. Attempt 2
  blind Opus — FAIL with bounded remediation (B1 the hires oracle
  derived from the listing's comments, not its DBRA code; B2 the
  $102/$104 witness family unswept; C1 the reserved block is $1E6–$1FC;
  C2 no F-SP11 element is discharged here; C3 two D5 sentences; C4
  Figures 4-11/4-13 opened, 6-9 a recorded deviation; C5 the partial
  first line after reset), attempt 1's items verified closed, option (b)
  CONFIRMED; all applied. Attempt 3 blind Opus (relaunched once after an
  API session limit cut the first run before it wrote anything) — FAIL
  with bounded remediation (B1 the first published line is 904 periods,
  not 828 — hpos 0 is the one colour clock no engine observes, and
  `den_units` is 80 after reset; B2 the BPLCON0-dowry claim family
  unswept; C1 the hires boundary moves right; C2 a Consequences sentence;
  C3 DIWSTRT/DIWSTOP in the mid-line set; C4 fifteen determinism suites;
  C5 C-DN3 names the dropped plane 6 and BPU = 7; C6 the `spr_armed`
  locator; C7 this status block), option (b) CONFIRMED; all applied.
  Attempt 4 blind Opus — PASS WITH CONDITIONS, zero blockers, six text
  conditions (C1 "eleven" → fifteen; C2 DIWSTRT/DIWSTOP in the record's
  mid-line set; C3 a hires unit is 16 periods; C4 the NTSC phase and the
  accessor's reset state pinned; C5 node0072's 4.5-vs-8.5 prose/arithmetic
  outlier recorded; C6 the `am_chipset.c` growth residual given its
  owner/trigger), applied. ADR-0037 RATIFIED 2026-09-03.
- **Gate 3 (2026-09-03, complete):** Opus `gate-new-mechanism-implementation`
  on `release/r0427-denise-playfield`: specification, the 154-check
  suite (twelve groups, one per D8 obligation), `check_denise_structure.sh`
  (7 mutation-tested checks), the implementation inside D8's bounds; the
  three chapter-3 listings run as real 68000 programs; one departure
  (D-1: `test_timing_master_clock.c`'s whole-chipset "no-op" memcmp split
  into the pre-R0427 prefix plus a positive `den_units` check — the
  chipset tick is no longer a no-op for an unprogrammed machine), four
  renderings R-1–R-4, eight test-authoring bugs recorded. Notes:
  `docs/gate3_implementation_notes.md`.
- **Gate 4 (2026-09-03, complete):** independent re-run of full
  `verify`: exit 0, 27,801 pass, 0 fail; every D8 obligation mapped to a
  passing group; bounds audited by diff; D-1 accepted and annotated.
  Report: `tests/host/validation_report.md`.
- **Gate 5 (2026-09-03):** FROZEN. Merged to main (edda771). Next in
  the Denise phase: R0428 (sprite serializers, priority, merge).
- **Gate 3 / 4 / 5:** as R0426.

## Scope boundary

IN: Denise's playfield pipeline from BPLxDAT to a colour value per
pixel clock, and the machine's Display Representation. OUT: sprites'
video, priority, collisions, interlace timing, light pen, genlock, ECS,
physical output.
