# R0575 - The F12 menu's margin and border (R-XD-FRAME; External Drives P4)

**Status (2026-11-29): Gate 1 DRAFT REVISION 3 after the blind Gate 2 attempts 1 and 2** (both PASS WITH CONDITIONS, no blocking: `docs/gate2/blind_review_1.md` at `85cd6a37`, `blind_review_2.md` at `af8d5571`; every item disposed in `docs/gate2/response_1.md` and `response_2.md`; `docs/gate2/mechanical_check.md`). Gate 0 DONE; his Gate 0 answers (`docs/gate0/risposte.md`: variant 1, the border white, the margin 6 pixels) and Gate 1 answers (`docs/gate1/risposte.md`: no option, two boots) are RECORDED; the rule-L figure in his Domanda 2 text was wrong (a menu-closed window) and is corrected in `docs/gate1/risposte.md`. Texts at revision 3: `docs/adr_0086_a5_draft.txt` (ADR-0086 Amendment A5; A4 is R0573's), `specs/menu_frame.txt`, `docs/gate1/sitting_plan.txt`. **Next: his ratification** (`docs/gate2/ratifica.txt`), then Gate 3 after R0573's freeze-merge.

**Milestone:** *External Drives* (`EXTERNAL_DRIVES_MILESTONE_STATE.md`), a fourth phase confirmed by him 2026-11-29 ("a: R-XD-FRAME (Recommended)", `docs/gate0/risposte.md`). Branch `r0575-gate0`.

**Model:** Sonnet 5.5 at every gate (rules 10-13): a drawing change in an established path, no new architecture. No deviation.

## What opens it
His words of 2026-11-27: "vorrei però che il menu F12 avesse un piccolo margine interno ed un bordo per separarlo meglio dallo sfondo"; "a: release a parte (Recommended)".

## Scope (proposed; Gate 1 writes ADR-0086 Amendment A5)
- In: a 2-pixel white border and a 6-pixel inner margin around the panel (his variant 1: 78 columns); the constants of `am_fb_rpi4.h` and `fb_panel_draw_row` (text rows 0 and 15 own the frame's index rows; `am_fb_panel_show` and `am_fb_rpi4_panel_attach` are unchanged); both composers (`AM_DM_COLS` 78, `AM_DM_COUNT_LAST`); `main.c:3649` holds as written. The older releases' tests that quote 80 columns are amended where they live (spec 13).
- Out: `fb_on_line` (T-ID), the machine, the input path, the tabs' logic, the font, R0573's and R0574's code.

## Gates
| Gate | what | state |
|---|---|---|
| 0 | facts, three variants previewed on the PC, questions | DONE 2026-11-29 |
| 1 | this document, ADR-0086 A5 draft (A4 is R0573's, ratified), spec, sitting plan; his two Gate 1 answers recorded | DRAFT REVISION 2 2026-11-29 |
| 2 | blind review, his ratification | attempt 1 DONE 2026-11-29: PASS WITH CONDITIONS C-1..C-10, N-1..N-5, all disposed; mechanical check; his ratification next (`docs/gate2/ratifica.txt`) |
| 3 | tests then code, host | after R0573's freeze-merge; rebase on `main` |
| 4 | a short sitting, his alone | - |
| 5 | freeze, merge | - |

## Dependencies and merge order
R0573 merges first and R0575 re-reads ADR-0086 A4 and the menu path on top (`docs/gate0_research.md` section 6). Declared regions are disjoint from R0573's and R0574's.

## Risks
K1 rule L with the menu open and a taller panel (V1/V2, 136 lines instead of 128): recomputed at Gate 1. K2 V2 at the 640 fallback grant undesigned. K3 two composers (EXT and non-EXT) under V1. K4 R0572's host tests assume 80 columns.
