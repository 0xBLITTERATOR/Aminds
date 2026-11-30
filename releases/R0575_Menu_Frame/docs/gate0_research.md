# R0575 Gate 0 research - the F12 panel's margin and border (R-XD-FRAME)

Model: Sonnet 5.5 (no deviation). Date 2026-11-29. Nothing in `src/` or `include/` changes at Gate 0; no board step.
Branch `r0575-gate0` from `main` 77355793. Previews: `docs/gate0/previews/`; harness: `tests/host/` (`run_dump.sh`, `dump_panel.c`, `preview_frame.py`).

## 1. Where the request stands
- His words (2026-11-27, R0572's sitting): "vorrei però che il menu F12 avesse un piccolo margine interno ed un bordo per separarlo meglio dallo sfondo"; "a: release a parte (Recommended)" (`releases/R0572_External_Drives_Menu/docs/gate4/risposte_round2.md`).
- Register row R-XD-FRAME (`EXTERNAL_DRIVES_MILESTONE_STATE.md:100`): own release, two or three variants previewed on the PC, an ADR-0086 amendment he ratifies, a short sitting. Opening confirmed 2026-11-29 ("a: R-XD-FRAME (Recommended)", `docs/gate0/risposte.md`).

## 2. The facts (every claim cited)
| fact | value | cite |
|---|---|---|
| panel size | 640 x 256 framebuffer pixels, 80 x 16 cells of 8 x 8 glyphs, a glyph pixel = 1 column x 2 rows | `am_fb_rpi4.h:111-118`; ADR-0086 D4.4 |
| storage | 8-bit indices, 640 x 128 (each row stored once, drawn on 2 rows) = 81,920 B a buffer, 163,840 B double | `am_fb_rpi4.h:116-117,150`; `am_fb_rpi4.c:1096` (`(top - TOP) >> 1`) |
| position | rows 128..383 (machine lines 108..235), columns `(cols-640)/2`: 16..655 at 672 wide | `am_fb_rpi4.h:115`; `am_fb_rpi4.c:1078,1095` |
| presented rectangle | 672 x 512 (wide grant), 640 x 512 fallback; the shipped image on the board read `672 x 512` | `am_fb_rpi4.h:83-85`; ADR-0058 A3.D5; `logs/r0572_c3b_f_wb13_df1.log:31` |
| fits test | `cols >= 640 && width >= px0 + 640 && height >= TOP + 256` | `am_fb_rpi4.c:1158-1160` |
| colours | index 0 background 05A, 1 text FFF, 2 separators 002, 3 cursor bar and write light F80 (indices 4-15 = 0); these are Workbench 1.3's COLOR00-03, so on Workbench the panel and the backdrop are the same blue | `am_fb_rpi4.h:125-134`; `am_fb_rpi4.c:1152-1154`; ADR-0086 A3.5 |
| grid constants | `AM_DM_COLS 80`, `ROWS 16`, `PAGE 10`; tied to the panel by one `_Static_assert` | `am_disk_menu.h:51-53`; `main.c:3649` |
| what fills the rows (shipped, AM_EXT_DRIVES) | row 0 tabs `F1 DF0 <light>` at 11-cell strides from cell 1, selected tab inverse, count right-aligned to cell 78 (cell 79 blank); row 1 drive row from cell 0; rows 2 and 13 rules (glyph rows 3-4); rows 3-12 list (`"  " + name + mark`, bar over all 80 cells); row 14 status from cell 0; row 15 help (72 chars) from cell 0 | `am_disk_menu.c:605-630,633-649,650-651,653-711,712-714,715-735`; `am_fb_rpi4.c:1285-1320` |
| non-EXT composer | R0573's image (no external drives) uses the single-tab form with the same rows and the same 78u | `am_disk_menu.c:745-815` (`:753`) |
| name capacity today | a list row shows a name whole up to 78 characters, 68 with the mark `"  (in DFn)"` (10 cells); measured on the real composer | `tests/host/dump_panel.c` thr mode, `docs/gate0/previews/thresholds.txt`; `am_disk_menu.c:482-497` |
| longest name on his card | 71 (measured at R0569) | ADR-0086 A2 Context 4 (`docs/adr/0086-disk-menu.md:743`) |
| font edge use | of 102 glyphs, 98 have ink in the 2 leftmost pixel columns, 22 in the 2 rightmost, 69 in glyph row 0; glyph row 7 only g j p q y | `preview_run.txt` (from `am_menu_font.c`) |

## 3. What a border and a margin cost
- A border of 1 pixel on all sides is not drawable without changing the panel's row storage: a stored row is 2 framebuffer rows (`am_fb_rpi4.h:116`), so top and bottom borders are 2 pixels tall; the left and right are given 2 pixels so the frame is uniform. All variants use 2.
- Vertical room is free: the grant is 512 rows and the panel uses 256 (128 above, 128 below). Horizontal room is 16 pixels each side at the wide grant, 0 at the fallback.
- A margin costs text columns only when the panel must stay 640 wide: 640 - 2 (2 + m) = 8 x columns, so m 2, 6, 10 -> 79, 78, 77 columns, rows unchanged (the margin rows are added to the panel's height).

## 4. The variants (renumbered 1-3 after the questions' order)
| | V1 border + margin | V2 grown panel | V3 border only |
|---|---|---|---|
| panel pixels (m = 6) | 640 x 272 at (16,120) | 656 x 272 at (8,120) | 640 x 256 at (16,128) |
| text grid | 78 x 16 (79 / 77 for m 2 / 10) | 80 x 16, unmoved | 80 x 16, edge pixels overwritten |
| list name whole | 76 (66 with mark) | 78 (68) | 78 (68) |
| buffer a / double | 87,040 / 174,080 B (+10,240) | 89,216 / 178,432 B (+14,592) | unchanged |
| machine lines covered | 104..239 (was 108..235) | 104..239 | 108..235 |
| needs the 672 grant | no | yes (656 > 640); fallback undesigned | no |
| code touched | `am_fb_rpi4.h` constants, `fb_panel_draw_row`; both composers (`AM_DM_COLS`, the two `78u`); `main.c:3649` | as V1 minus the composers, plus `fb_on_line_panel`'s `px0`/width and `fits` | `fb_panel_draw_row` only |
| text damage | none | none | measured below |
- V3's damage, measured (`preview_run.txt`): the border overwrites 326 / 418 / 310 ink pixels (scenarios s1 / s2 / s3), almost all in the tab row's top glyph row (242 / 296 / 226), the left stroke of the first letter of the drive row and of the help row, and the descenders of the help row; in s2 also the last cell of two long names.
- `fb_on_line` is not touched in any variant (T-ID stands); V2 changes `fb_on_line_panel` (A1's function), V1 and V3 only its constants' values.
- Cost per line when open: the panel's copy replaces Denise's stores over the same span (ADR-0086 D4.6, an assumption, R-DM-COST); V1/V2 cover 136 lines instead of 128. Gate 1 recomputes `panel_cost.py` and decides whether the sitting re-reads rule L with the menu open.

## 5. Previews: method
Real code path: `run_dump.sh` builds R0550's scratch copy of `am_fb_rpi4.c`, the real `am_disk_menu.c` (AM_EXT_DRIVES, AMINDS_DISK_MENU) and `am_menu_font.c` on the host, drives `am_dm_row_text` + `am_fb_panel_set_row_span` + `am_fb_panel_render`, and dumps the panel's index buffer. For V1 the composer is a scratch copy with `AM_DM_COLS` 79/78/77 (two substitutions asserted). `preview_frame.py` re-draws every row from cells, attributes, spans and glyph bytes and requires equality with the real buffer (PASS, in `preview_run.txt`), then lays out the proposed frame (border, margin, grown rectangle) around it. Not real: the frame (it is the subject), the backdrop (synthetic, not Denise), the names (synthetic). Scenarios: s1 typical, s2 worst case (256 entries, names of 77, 67 and 100 characters, a 90-character drive name, a status line), s3 the F3 tab not connected.

## 6. Concurrency and the amendment
- R0573 (branch `r0573-gate0`, Gate 3b) has ADR-0086 **A4** RATIFIED 2026-11-26 (producer of the keyboard, rule L on the pair; "The menu itself is untouched", A4.4/A4.6): `git show r0573-gate0:docs/adr/0086-disk-menu.md`, line 1101. R0575's amendment is therefore **A5**. R0574 touches ADR-0090 and ADR-0093 only.
- A5 would annotate: D4.4 geometry (`:151`), D4.5 storage (`:152`), D4.6 cost, D4.7 memory, D4.8 constants, Question 4 (a) "80 x 16" (`:422`, V1 only), A2's "78 characters" and A3.5. Disjoint from A4's rows (D1.1, D1.6, D2.x, A3.11, D2.1).
- Rule 3 declared regions (proposed): `src/hal/rpi4/am_fb_rpi4.{h,c}` (panel constants, `fb_panel_draw_row`; V2 also `fb_on_line_panel`, `am_fb_rpi4_panel_attach`), `am_disk_menu.{h,c}` (V1), `main.c:3649` (the assert; `ks_menu_step` at `:3972-3989` only if COLS changes), R0572's `tests/host` (80-column assumptions), ADR-0086. R0573's `main.c` hunks are at `:2838-2995` (ks_on_status), plus `kbd_input.c/h`, `usb_*`, CMake: disjoint. R0573 touches neither `am_fb_rpi4.*` nor `am_disk_menu.*`.
- Merge order: R0573 first (its sitting S3a is on the current panel; his round-2 text said a frame merged first would force R0573's sitting to be redone); R0575 re-reads A4 and rebases on top. R0573's image has no external drives, so V1 must change the non-EXT composer too.

## 7. Model decision (rule 10-13)
Sonnet for all gates: a drawing change in an established path (R0572's panel precedent), no new architecture or machine state. Gate 2 blind review on the amendment.

## 8. Gaps
- No source for the original Amiga's window border colours is used; the colour is his aesthetic choice (Domanda 2).
- V2's behaviour at the 640 fallback is undesigned (Gate 1 if chosen).
- Rule L with the panel 8 lines taller: computed at Gate 1, not measured.
- The previews' backdrop is synthetic; his screen's scaling (1080p, nearest) shows a pixel as about 2.1 screen pixels (ADR-0058 A4 D3-A4, per R0572's preview).

*(2026-11-29: sections 4 and 6 named `am_fb_panel_show` as touched and Question 4 (a) at `:421`; the Gate 1 design leaves `am_fb_panel_show` and `am_fb_rpi4_panel_attach` unchanged (the frame is owned by text rows 0 and 15, spec 3), and the line is `:422`. Gate 2's C-10. Fixed, not worked around.)*
