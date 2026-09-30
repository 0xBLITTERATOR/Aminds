# R0504 — *State of the Art* on the Reference: the LINE-mode D write follows USEC

**OPENED 2026-09-29**, the first release of the Frozen Reference milestone's step (2)
(Roadmap v2.0 §9B: make the acceptance set run on the cycle-exact machine),
under Manifest §28.3 (a validated machine-behaviour change). **Owner:** the
Frozen Reference milestone. **Model in force:** Fable (rule 14; main session).

## The decision, and its ratification

**Ratified by Francesco on 2026-09-29 ("Ok ratifico")**, recorded here and not in a
separate ADR text at his choice (the same form as Manifest v2.0's decision
record; the ADR carries a dated pointer to this document):

> In the blitter's LINE mode the pixel write at BLTDPT is **enabled by
> BLTCON0.USEC**; **USED has no effect** on it; with USEC clear **nothing is
> drawn**. ONEDOT's suppression, the zero detect, the octant stepping and
> AREA mode (whose D write stays gated by USED) are unchanged. ADR-0036 D4
> step 5 is amended accordingly; the rule is convention **C-BL23**, its
> trigger a hardware capture of a LINE blit with exactly one of USEC/USED set.

Grounds, in the project's evidence classes: the Authorized Technical Ground
Truth prescribes SRCA, SRCC and DEST set for lines (AHRM node0128 :131,
node0129 :43) and is **silent** on the behaviour when DEST is clear; the two
admitted hypothesis-grade cross-checks agree — WinUAE 5.0.0 `975a167c`
`blitter.cpp:727–733` (*"D-channel state has no effect on linedraw, but C
must be enabled or nothing is drawn"*) and vAmiga `7ae95310`
`Core/Components/Agnus/Blitter/SlowBlitter.cpp:1449` (`lockD = … || !useC`),
their independence not established; and original software on original
hardware, gross outcome: *State of the Art* (1992) draws every dancer with
BLTCON0 = `$xA4A` (USEA + USEC, no USED) and has shown them on A500s for
three decades.

## Gate 0 — what was found

Measured on the host model from `main` `0b977f60`; ROM and ADF read in
place, no byte reproduced; the evidence is the machine's own output
(`docs/evidence/`). The demo boots, streams 97 tracks with no retry
(259–261 ms each), plays its music and reaches its end screen — but every
dancer scene is empty: the six plane buffers are zero except the one the
demo points into its streaming ring (`planes_f6250_before.png`). The
scene's code draws with the blitter in LINE mode (BLTADAT `$8000`, BLTBDAT
`$FFFF`, BLTCON0 `$xA4A`, 123 BLTSIZE writes in 16 frames —
`blitter_registers_f6000-6016.txt`), then fills. The Reference wrote a LINE
pixel only with USED set (D4 step 5), so every line was computed and
discarded. A reverted host experiment with the one predicate changed showed
the dancers in every scene (`after_frames_3750-10000_experiment.png`).

*An instrument error, recorded:* a per-step poll of `blt_busy` counted zero
blits — with BLTPRI set, a CPU step that meets a busy blitter is denied the
bus until the blit completes, so at step boundaries the blitter is never
busy. The register log was the instrument that could see it.

Dependency analysis: no new architecture, no new CPU state — one predicate
in an existing datapath. Main session; the ratification above stands in
place of a blind Gate 2 on an amendment text, at Francesco's decision.

## Gate 1 — specification

`specs/`: none beyond the decision above and the acceptance table below,
which is the whole specification of a one-predicate change.

| # | LINE blit, node0129's programme | expected |
|---|---|---|
| T1 | USEA + USEC + USED | 8 pixels drawn (unchanged) |
| T2 | USEA + USEC (the demo's `$xA4A`) | the same 8 pixels |
| T3 | USEA + USED, no USEC | nothing drawn |
| T4 | USEA + USEC with ONEDOT | exactly one pixel per scan line |
| T5 | AREA mode, USEA + USEC without USED | destination untouched |
| T6 | after T2 | BZERO = 0 |

## Gate 3 — implementation

`src/machine/am_chipset.c`, `blt_line_pixel`: the write predicate's
`BLT_USED` → `BLT_USEC`, with a comment naming this release, the sources and
C-BL23. Nothing else in `src/` or `include/`. Test
`tests/host/test_blitter_line_usec.c` in this release's own directory,
registered in `CMakeLists.txt` (executable, `add_test`, the `verify` chain).

## Gate 4 — host

| | |
|---|---|
| this release's suite | **6 checks, 0 failures** (T1–T6) |
| host `verify` (Release build) | **rc 0, 29,672 `[PASS]`, 0 `[FAIL]`** (+6 over R0498's 29,666) — `logs/r0504_verify.log` |
| `test_blitter_line_kickstart` | the 28 Kickstart 1.3 line programmes unchanged, green |
| the demo, whole run (13,000 frames) | dancers in every scene (`after_frames_dancers_ratified_build.png`), stills unchanged (`after_frames_stills_ratified_build.png`), same frame timeline as before (`frame_status_after_ratified_build.txt`) |
| cross build `r0504-bench` | rc 0, `kernel8.img` **872,148 B**, diskette named at configure time *State of the Art (Spaceballs).adf*; boot-image check **40 PASS, 0 FAIL** — `logs/r0504_boot_image_check.log` |

**Disclosed, not decided here** (the step-(2) criterion for this title is
Francesco's eye and ear on the board): the grainy textures behind the
dancers come from plane pointers the demo itself computes (plane 6 inside
its streaming ring; the `$050000` scene's plane 2 inside its own code and
Copper list — `bpl_pointer_writes.txt`); the streaked look of the
white-dancer scene (frames 6500–7500); frame 4000 shows texture only. Each
is either the demo's intent or a further Reference question; a real-machine
or Amiberry comparison by Francesco settles which. Also: the demo's own
SOFT interrupt fires 110 times in 251 frames where its handler's cadence
suggests ≈ 125; POTGOR bit 10 (its pause test) reads 1 throughout, so the
cause is elsewhere and is left as an observation.

## Gate 4 — the board (Francesco)

Image `r0504-bench` (`NEXT_BENCH_SITTING.md`). The question is one: **do the
dancers appear, in every scene, with the music, and does `ratio` stay
stable?** His judgement by eye and ear plus the `ratio` trace is the
criterion.

## Gate 4 — the board, read (2026-09-30)

`docs/board_sitting_2026-09-30/`: the run reached the end screen at
t = 255 s on the host's frame timeline; **the dancers appear**; `ratio`
dips to 88 and the audio `late` count saturates in the blitter-heavy
scenes — recorded as the Reference's board baseline for this title.
Francesco reported artefacts and scenes not drawn correctly; his Amiberry
screenshots showed the grain, streaks and shattering to be the demo's own,
and the one scene type that is genuinely wrong — the pastel scenes — is a
second Reference defect (the Copper SKIP's comparison instant), opened as
**R0505**. This release's own criterion — the LINE-mode D write — holds on
the board as on the host.

## Gate 5 — FROZEN 2026-09-30

On Francesco's instruction (*"congela R503"*, read as this release: R0503
was already frozen). §32.1 functional: the LINE write follows USEC, T1–T6
green; §32.2: one predicate, the decision ratified and pointed to from
ADR-0036; §32.3: host `verify` 29,672/0 at Gate 3, the board run above;
§32.4: this document, `docs/evidence/`, `docs/board_sitting_2026-09-30/`.
Known limitations: the pastel scenes (R0505); the demo timeline's lag
against vAmiga (R0505's document, Gate 0); R0502's `carried.txt` still
names R0472.
