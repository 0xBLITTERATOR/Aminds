# R0575 - The F12 menu's margin and border (R-XD-FRAME; External Drives P4)

**Status (2026-11-29): Gate 0 DONE**; his Domande 1-3 ANSWERED the same day (`docs/gate0/risposte.md`: variant 1 "a: bordo + margine, 78 col (Recommended)", the border white "a: bianco (Recommended)", the margin "a: 6 pixel (Recommended)"). **Gate 1 DRAFTED 2026-11-29** (Sonnet 5.5): `docs/adr_0086_a5_draft.txt` (ADR-0086 Amendment A5; A4 is R0573's), `specs/menu_frame.txt` (revision 1), `docs/gate1/sitting_plan.txt`, `docs/gate1/domande.md` (two questions: no option / an option, one or two boots), `docs/gate1/question_check_gate1.txt`. Next: the blind Gate 2 (a separate reviewer), then his ratification.

**Milestone:** *External Drives* (`EXTERNAL_DRIVES_MILESTONE_STATE.md`), a fourth phase confirmed by him 2026-11-29 ("a: R-XD-FRAME (Recommended)", `docs/gate0/risposte.md`). Branch `r0575-gate0`.

**Model:** Sonnet 5.5 at every gate (rules 10-13): a drawing change in an established path, no new architecture. No deviation.

## What opens it
His words of 2026-11-27: "vorrei però che il menu F12 avesse un piccolo margine interno ed un bordo per separarlo meglio dallo sfondo"; "a: release a parte (Recommended)".

## Scope (proposed; Gate 1 writes ADR-0086 Amendment A5)
- In: a border (2 px) and, per his choice, an inner margin around the panel; the chosen variant of three (V1 border + margin at 78 columns, V2 grown panel, V3 border only); the border colour; the margin size; the constants of `am_fb_rpi4.h`, `fb_panel_draw_row`, `am_fb_panel_show`; V1 also both composers and `main.c:3649`.
- Out: `fb_on_line` (T-ID), the machine, the input path, the tabs' logic, the font, R0573's and R0574's code.

## Gates
| Gate | what | state |
|---|---|---|
| 0 | facts, three variants previewed on the PC, questions | DONE 2026-11-29 |
| 1 | this document, ADR-0086 A5 draft (A4 is R0573's, ratified), spec, sitting plan, his two Gate 1 questions | DRAFTED 2026-11-29 |
| 2 | blind review, his ratification | - |
| 3 | tests then code, host | after R0573's freeze-merge; rebase on `main` |
| 4 | a short sitting, his alone | - |
| 5 | freeze, merge | - |

## Dependencies and merge order
R0573 merges first and R0575 re-reads ADR-0086 A4 and the menu path on top (`docs/gate0_research.md` section 6). Declared regions are disjoint from R0573's and R0574's.

## Risks
K1 rule L with the menu open and a taller panel (V1/V2, 136 lines instead of 128): recomputed at Gate 1. K2 V2 at the 640 fallback grant undesigned. K3 two composers (EXT and non-EXT) under V1. K4 R0572's host tests assume 80 columns.
