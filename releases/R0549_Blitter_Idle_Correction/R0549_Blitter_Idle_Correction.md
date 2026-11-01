# R0549 — Blitter Idle Correction: an idle template entry leaves the bus open (R-BL-IDLE, R0507's rule 1)

**Status: Gate 0 DONE 2026-11-01. Awaiting Francesco's answers (`docs/domande_ratifica.md`, D1–D6).** No Gate 1 artifact beyond the drafts is final, and nothing is implemented.

**Model in force for this step: Opus 5.5** (`claude-opus-5-5`), a delegated fork of the orchestrating session. **Recorded deviation (rule 14):** rule 11 sets Gate 0 on Sonnet. The model decision for the release is in `docs/gate0_research.md` §8.

**Kind:** a **Reference-correcting release** (Manifest §28.5, §31.4) by base plus patch (`reference/README.md`, ADR-0023 Amendment A1). Its precedents are R0530 and R0531. It amends ratified ADR-0036, so it needs **Francesco's ratification** before Gate 3 (§6.3).

**Branch:** `r0549-gate0` (worktree `/home/francesco/projects/r0549-wt`), from `main` `b2557664`.

## Why now

R-BL-IDLE's trigger fired on 2026-11-01: "an observation on original hardware of the opening hands scene". Francesco found video `6LQZejQ3t54`, an Amiga 500 filmed with a camera while loading *State of the Art* from floppy, with no expansion named. In it there is **no comb** in the hands scene, **the music ends as the dancer leaves**, and the two text screens are **30 s** apart. His words, verbatim:

- "qui senzaombra di dubbio è un A500 che fa firare State of the art e non presenta e si comporta come Aminds con la regola 1."
- "1: no; si; FUNNY NICE CODE: 00:56; VERY CRAZY MUSIC: 01:26. 2. IL Video, viene ripreso con un telecaremera un vero A500 che carica la demo dal floppy. niente."

His request (2026-10-31): "voglio che aminda abbia questo comportamento che mi sembra verosimile". His priority: "io vorrei dare priorità al riatdo su state of art ed alla lineetta su capricorn".

The Reference, under C-BL1, shows the comb and a 3.15 s gap. R0507's rule 1 removes both (R0547: `docs/research/r0547_sota_music_tempo/`).

## Scope

- **ADR-0036 Amendment A3** (`docs/adr_0036_a3.md`, PROPOSED):
  - C-BL1 re-decided: an IDLE entry needs an open slot, executes in it and claims nothing;
  - new convention C-BL24 for the LINE D slot;
  - the rejected alternative's second ground annotated.
- **The hunk in `blt_tick`**, in `src/machine/am_chipset.c` and by `reference/corrections/R0549_blitter_idle.patch`, and the new tag `frozen-reference-r0549`.
- **C-BL1's assertions re-derived where they live**, plus new cases in this release's `tests/host/`.
- **`golden/`** regenerated and compared on the three titles.
- **The Oracle at epsilon = 0.**
- **The machine-tree pins re-cut**, with a blast-radius sweep.
- **The board images and baselines rebuilt**, and a board sitting by Francesco.

The step-by-step plan is in `docs/correction_plan.md`.

## Out of scope

- **Rule 2** (fill mode with D and without C costs one more idle). C-BL19 stays; the errata WinUAE cites is outside the corpus.
- **R-CAPRI-LINE** (the dash in *Capricorn One*). It is a different defect: BPLCON1 through Denise's history tap, ADR-0037 D3 (`docs/research/r_capri_line/findings.md`). Its decision is separate.
- **A2's release rule** (C-BL2, C-BL22), which is unchanged.
- **Every HAL file**, `include/`, `tools/` and `third_party/`.

## Dependencies and order

- **R0548** (level 2 of B1-HANG) is reserved and not opened. It touches `src/hal/rpi4/` only, so the two releases share no file. Integration is serialised.
- **The Components on Cores closure audit** is still a proposal to be written. R0549 moves the Reference and every board baseline, so the audit is best written after it, stating that the acceptance (R0546 sitting (b2)) was read on `frozen-reference-r0531`.
- **Recommended order:** R0549, then R0548, then the closure audit (question D4).

## Gates

| Gate | state |
|---|---|
| 0 | **DONE 2026-11-01** (Opus 5.5, a recorded deviation). Record: `docs/gate0_research.md`, covering the Family A sweep and dispositions, the primary statements quoted, the reconciliation reading (§4), the secondary observation and its reliability, the dissent, the measured consequences and the dependency/model decision |
| 1 | **Drafts written, awaiting his answers:** `docs/adr_0036_a3.md` (PROPOSED, revision 1) and `docs/correction_plan.md`. His answers to D1–D6 make revision 2 |
| 2 | Recommended: a blind review on Opus (`gate-architecture-review`), as R0530 and R0531 had (question D6), before ratification |
| 3 | not started: bounded by A3.6 and the plan |
| 4 | not started: `verify`, the Oracle, the board sitting (Francesco alone) |
| 5 | not started |

## His decisions

None yet. The questions are in `docs/domande_ratifica.md`.
