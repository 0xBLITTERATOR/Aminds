# R0428 — Denise, part 2: sprite serializers, priority, and the merge

**Status:** **FROZEN (Gate 5), 2026-09-03.** Gates 0–5 complete. The
sprite serializers, attachment, video priority and the merge into the
Display Representation are implemented per ADR-0038 D1–D7, merged to
main at e9f6bcf, and full verify is green (27,997 assertions, 0
failures; `test_denise_sprites` 182 checks). Host-side only; no
bare-metal step. Gate 3 departure D-1 and renderings R-1–R-7 annotated
in the ratified ADR in place (rule 14). ADR-0038 ratified 2026-09-03
("Continua"). **Date opened:** 2026-09-03. Written at kickoff.
**Milestone:** Custom Chipset. **ADR:** a new ADR is expected (Gate 1),
blind-reviewed at Gate 2, ratified by Francesco before implementation
(Manifest §4.1, §6.3). **Model policy:** decided once by Gate 0's
dependency analysis; the expectation is new architecture (eight
serializers with horizontal comparators, the attach mechanism, the
five-position playfield/sprite priority, and the merge into R0427's
Display Representation), hence Opus for Gates 2 and 3. **Ground truth:**
AHRM chapter 4 in full (nodes 00AE–00D1), chapter 7's priority nodes
(0155–0159), Appendix A's sprite and colour nodes, Figure 4-13 (the
sprite control circuitry, opened at R0427) and Figures 4-11/7-2, the
sprite listings (node02D2 sprite_display.asm, node02D3 sprite_move.asm),
the RKRM only for corroboration; Emu68/WinUAE are not sources.

## Objective

Make the eight sprites visible: for each channel, a horizontal
comparator that starts the channel's two parallel-to-serial converters
when the beam reaches HSTART while the channel is armed, the two-bit
(or, attached, four-bit) colour code per pixel from SPRxDATA/SPRxDATB,
the colour lookup in registers 16–31 with code 0 transparent, the fixed
inter-sprite priority, the playfield/sprite placement BPLCON2's PF1P/
PF2P select, and the merge of the winning colour into the per-period
Display Representation R0427 created — keeping the per-pixel planar
codes and adding the per-pixel sprite presence R0429's collision logic
will consume.

## Scope

IN: the sprite serializers (per channel: the comparator against
HSTART at lores-pixel resolution, the ARM latch R0412 already stores,
the two shift registers, one shift per lores pixel — node00C8); attached
sprites (ATT in the odd channel's CTL, four-bit codes, Tables 4-5/4-7);
sprite colour lookup (Tables 4-6/4-7); fixed sprite priority (lower
number in front); the playfield placements PF1P2-0/PF2P2-0 of BPLCON2
(Tables 7-1/7-2, including node0159's "PF2P are the priority bits for
normal (non-dual) playfields"); the merge into `den_line`; a per-period
sprite-presence record for R0429; the DMA-off vertical bar (node00BE:
the most recently fetched line keeps displaying); manual-mode display
(F-SP9); the sprite side of the display window (node006F: sprites are
clipped by it); Figure 4-13 read as the block diagram it is.

## Exclusions

- **Collisions** (CLXCON/CLXDAT) — R0429; this release records what it
  needs (per-period sprite presence per pair) and nothing else.
- **Interlace timing** — its own release.
- **ECS/AGA sprite features** (SuperHires positioning, 70 ns sprites,
  BPLCON3/4, FMODE) — Roadmap §12.
- **Light pen, genlock, physical output** — as R0427.
- **Bare-metal target validation** — none in this release.

## Constraints

As R0427: Manifest §7.3, §6.4 (every rule traces to chapter 4/7 text,
figure or worked example), §7.2, §6.5 (R0427's `den_tick` is extended at
its merge point D3 step 5 — the ADR names the exact insertion; the
playfield pipeline is not refactored); the F-SP11 partial order; R0412's
stored-not-consumed state (`spr_armed`, HSTART, ATT, SPRxDATA/DATB)
consumed, not re-modelled; determinism (scalars only); invariance: every
pre-R0428 suite green, R0427's suite unchanged (no sprite armed → the
playfield alone).

## Expected behaviour

The manual's own vectors: the spaceship sprite (node00B8/00C6) —
"V = 65, H = 128" in the chapter's prose, i.e. VSTART 109 and HSTART 192
on the register axis, 63 lores pixels into the standard window (the
chapter's horizontal offset is a halved figure; ADR-0038 C-DS1) —
appears with its transparent pixels showing the background, the attached version with fifteen colours from registers
17–31; sprite_display.asm's display; Figure 7-3's disappearing sprite
under PF1P = 0 / PF2P = 2 with PF2PRI = 1; overlapped sprites (Figure
4-11) with the lower number in front; a sprite clipped by the window;
sprite DMA turned off mid-sprite leaving the vertical bar (node00BE).

## Completion criteria

1. Gate 0 record under the two-family protocol — including Figure 6-9
   opened (the R0427 deviation row's trigger) and Figures 4-11/4-13/7-2
   re-dispositioned from the R0427 mirror.
2. ADR proposed, blind-reviewed, ratified.
3. Gate 3 within the ADR's bounds; Gate 4 on the Display Representation;
   full verify green with the pre-R0428 suite unchanged.
4. Gate 5 freeze, register rows, push.

## Machine configuration baseline (Manifest §10.2)

Unchanged: 512 KB chip RAM, 512 KB slow RAM at $C00000, no fast RAM,
Kickstart 1.3 target; PAL, OCS Agnus 8371, OCS Denise 8362.

## Gate plan

- **Gate 0 (2026-09-03, complete):** `docs/research_gate0.md` — 156
  body-text hits dispositioned, chapter 4 in full, Figures 4-11/4-13/7-2
  re-read and 6-9 opened, F-DS1–F-DS14, C-DS1–C-DS8, Opus for Gates 2–3.
- **Gate 1 (2026-09-03, complete):** ADR-0038 drafted.
- **Gate 2 (2026-09-03, in progress):** attempt 1 blind Opus — FAIL with
  bounded remediation (B1 the bounds enumerated not swept; B2 the D1
  growth arithmetic; C1–C11), all applied. Attempt 2 blind Opus — FAIL
  with bounded remediation (B1 the sprite/window offset is 0, not +65 —
  sprite_move.asm's bounce limits and the shared (0,0) axis decide; B2
  C-DS7 had no mechanism — converters keep shifting across the line
  boundary; C1–C6), all applied. Attempt 3 blind Opus — PASS WITH
  CONDITIONS, zero blockers, eight text conditions (C1 the outlier's
  mechanism — a halved window offset on an unhalved sprite axis; C2 a
  stale "p − 65" in the record; C3 two more claim sites; C4 ADR-0037
  C-DN8's definition annotated; C5 a CTL write mid-shift — C-DS10; C6
  the inherited citations; C7 obligation 8's numbers and the vertical
  case; C8 this document's "V = 65, H = 128"), applied. ADR-0038
  RATIFIED 2026-09-03.
- **Gate 3 (2026-09-03, complete):** Opus on `release/r0428-denise-sprites`:
  specification, the 182-check suite (fourteen groups), the structural
  check's four new checks, the implementation inside D8's bounds;
  sprite_display.asm run as a real 68000 program; one departure (D-1:
  the Denise block header's reads/writes comment), renderings R-1–R-7,
  seventeen mutation tests all caught, three test-authoring bugs
  recorded. Notes: `docs/gate3_implementation_notes.md`.
- **Gate 4 (2026-09-03, complete):** independent re-run of full
  `verify`: 27,997 pass, 0 fail; every obligation mapped; bounds audited
  by diff; D-1 accepted. Report: `tests/host/validation_report.md`.
- **Gate 5 (2026-09-03):** FROZEN. Merged to main (e9f6bcf). Next:
  R0429 (collisions), the Denise phase's last element.
