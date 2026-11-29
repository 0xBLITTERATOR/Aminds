# R0575: blind Gate 2 review, attempt 1

- **Input:** `r0575-gate0` at `02fb0ab5`, from a `git archive` into `/home/francesco/aminds-build/r0575-g2-review1/tree/`; R0573's ratified A4 read from `git show r0573-gate0:docs/adr/0086-disk-menu.md` (head `c5d35dd6`; A4 at line 1101).
Reviewer: Claude Sonnet 5.5 (claude-sonnet-5-5), read-only, blind (no session context).

**Read.** Under review: `docs/adr_0086_a5_draft.txt`, `specs/menu_frame.txt`, `docs/gate1/sitting_plan.txt`. Context: Release Document, `docs/gate0_research.md`, `docs/gate0/` and `docs/gate1/` (domande, risposte, question checks, previews, `thresholds.txt`, `preview_run.txt`, `var1_s1.png` viewed), CLAUDE.md, EXTERNAL_DRIVES state row R-XD-FRAME, CONCURRENT_RELEASE_PROTOCOL rules 3 and 10-13, ADR-0086 in full parts (D3-D8, A1, A2, A3, A4 by diff), code: `am_fb_rpi4.{c,h}`, `am_disk_menu.{c,h}`, `main.c` (1853-1855, 3647-3652, 3925-4000, 5134), CMake blocks, `check_fb_on_line_identity.sh`/`tid_identity.py`, R0564/R0569/R0572 host tests and refs, R0572 gate3 T-ID records, R0564/R0572 freeze records, R0572 blind_review_1 as format.

Recommendation: PASS WITH CONDITIONS

## BLOCKING
None. The geometry, arithmetic and citations hold (see "Checks that passed"). The conditions are text and test-definition fixes, all doable before ratification or at Gate 3 start.

## CONDITIONS

**C-1. Spec 12.3 (iv) is off by two against 4.3 and the ADR.**
- `menu_frame.txt:157` says a `dm_put3` row with `lp+ln+lq` of 77 or 78 is "whole in O, cut in N", and ">= 79: both cut", and (ii) uses "<= 76". Code: `am_disk_menu.c:487` is whole iff sum <= COLS. N (78) is whole up to 78; O (80) whole up to 80. So N is cut and O whole for sums 79 and 80 only; both cut from 81; (ii) holds to 78. Spec 4.3 (`:88-89`, list row sum = ln+2, ln 77/78 cut) and A5.4 agree with the code; 12.3 (iv) does not. Implemented as written it would fail a correct implementation or be "fixed" wrongly.
- Also (iv)'s "same distance from the row's end" is false (O's mark ends at index 77 for sum 78, N's cut mark at 77 for sum 79: different distances).
- Fix: rewrite (ii)-(iv) with sums <= 78 / 79-80 / >= 81, and state the mark's cells explicitly.

**C-2. T-ID as specified cannot run, and only F is covered.**
- Spec 12.1 (`:149`) says the base is "the R0572 shipped image's ELF" and the script is unchanged. `check_fb_on_line_identity.sh:26-36` hard-fails unless BASE_IMG's sha256 is `kernel8-r0559-shipped.img` (a0c8f9dc...) and diffs fb_on_line's text against `a2b1e900`. R0572's `docs/gate3/tid_identity_F.txt:1-3` ran with the R0559 base.
- For H, R0572 used a different base (H built OFF at B; `tid_identity_H.txt` FAILED against the F base, 128 vs 152 instructions; `tid_identity_H_vs_H_off.txt` PASS). Spec 14.6 (`:184`) runs T-ID on F only, yet A5.8 (1) claims the identity for all ON images and R-FR-H (H is never booted) rests on it.
- Fix: name the bases exactly (F: R0559 shipped ELF via `build_shipped_r0559.sh`; H: H built at the base commit), require T-ID on F and H, and add a Gate 3 step 0 canary (constants-only build, T-ID run) because clause (A) entry mod 64 depends on the link layout (R0572 held it with the identical address 0x809d0; that is evidence, not a guarantee). State the fallback if (A) fails (A1.7's reading is cited but not described).

**C-3. The pinned base composer cannot be built at 80 columns as specified.**
- `ref/am_disk_menu_r0569.c:17` and `ref_xd_wrap.c` include the live `am_disk_menu.h`; after A5, `AM_DM_COLS` is 78, so "O" would compose at 78 and 12.3's identity is vacuous or wrong. Spec 12.3/1.4 pin only the `.c` (12.2 pins the driver `.c/.h`). R0572's ref is R0569's non-EXT shape only; the shipped EXT shape (the one that matters) has no pin yet.
- Fix: state that both `am_disk_menu.{c,h}` of main 77355793 are pinned (sha256), compiled in their own TU with renamed symbols and their own header copy, for both shapes; same for the stubs `xd_menu_prologue.h:36-38`.

**C-4. The rule-L margin is mislabelled, here and in what he was asked.**
- A5.7, A5 Context 7, spec 7.4 and `gate1/domande.md` / his Domanda 2 text call -3,106 us "the worst open-menu reading" and 1,894 us "the margin left with the menu open". `gate5_freeze.md:35`: -3,106 is t = 120, menu closed; open windows were -1,173 (t=35) and -1,756 (t=40). The newest reading on the shipped image is R0572 boot 1 (`R0572 gate5_freeze.txt:44`: 75 windows, worst -2,375 us, menu opened once at t=30-50), not cited.
- The error is conservative but is in the text he ratifies and in the question he answered. Also +21..23 us (about 1 % of a margin) cannot be observed in a window reading: boot 2 can confirm the -5,000 us bound only.
- Fix: correct the wording in ADR, spec, sitting plan; use R0572 boot 1 as baseline; say boot 2 tests the bound, not the increment; give the pass criterion and what happens on failure (return to Gate 1, 7.6's rule).

**C-5. A3.12 / his D7 a promise is ended without being annotated.**
- ADR-0086 D8.2's R0572 note (`:236-238`) and A3.12 (~`:977`) ratify that an AM_EXT_DRIVES=OFF build is literally the R0569 image (his D7 a). With no option, R0575's OFF-EXT build carries the frame and 78 columns (the non-EXT composer and panel are shared). A5's table has one row "D8.2: note A5.8 (which images change)" and A5.8 speaks only of AMINDS_DISK_MENU=OFF.
- Fix: add an explicit row for A3.12 and the D8.2 note: the literal EXT=OFF identity holds up to R0572's commit only; `r0572_identity` (`CMakeLists.txt:4447`, DISABLED) and `build_identity_r0572.sh` are bounded to that pair. Put it on his ratification sheet as a session consequence of his Gate 1 Domanda 1 a.

**C-6. Texts still hedge on answers he has already given.**
- His Gate 1 answers are recorded (`gate1/risposte.md`: no option, two boots). Stale: A5.8 "If he prefers an option", A5 "Questions for Francesco" ("Gate 1's two ... are on domande.md"), spec 9.5 and 10.2 ("boot 2 is his choice"), sitting plan boot 2 ("c'è se rispondi 'a'..."), Release Document status line (no mention of risposte.md), question_check items 28-29. The ADR names D-A5-1 but not the second answer, and its Evidence line omits `gate1/risposte.md`.
- Fix: cite both answers as decided (name D-A5-2), delete the conditionals, add the file to Evidence.

**C-7. Spec 13's inventory of 80-column tests is incomplete.**
- Missing: `R0569 .../test_dm_longname_swap.c:58` (`strncmp(cell[14], want, 79)`, `cell[14][79] == AM_DM_CELL_CUT`: breaks at 78 columns); `R0572 .../xd_menu_prologue.h:36-38` (stubs `memcpy(p->cell[r], cells, 80)` into a 78-wide row); `test_dm_panel.c:10` (comment "rows 128..383"), `:255-259` (`cells[80]`, `% 80u`); `mutate_r0572.sh` (disabled in verify, `CMakeLists.txt:4447`, so its `once()` patterns can break silently).
- Fix: replace the list with a grep-driven inventory (R0572 had `gate3/sweep_inventory.txt`) over `\b80\b|\b79\b|\b78\b|\[80\]|cell 7x` in every release `tests/host`, recorded at Gate 3.

**C-8. The placement argument of A5.9 / spec 8.2 does not transfer from A2.4.**
- A2.4 (`0086:769`) argued 0xC000 is a multiple of the 64 B line, the 4 KiB page and the 16 KiB L1D way. A5's net +10,208 B rounds to 10,240 or 10,176 (multiples of 64 only; 10,240 = 2.5 pages). Later `.bss` objects therefore change their 4 KiB/16 KiB alignment and L1D set mapping, which A2.4's argument excluded. `check_cck_structure.sh` masks data addresses.
- Fix: do not cite "line and page"; state the shift and that boot 2's rule-L reading, not the structure check, is what covers it (it also makes C-4's baseline matter).

**C-9. Test and mutant gaps (spec 14).**
- (a) 14.5 (c) lists thresholds 76/66/73 only. Rows differ: catalogued drive row 73 (lp 5); foreign `" (not in the catalogue)"` 50 (lq 23); `"DFk: empty - "`+`" is being inserted"` 47; `"Inserting "` 68; status rows `"eject refused: "`... Require an oracle-derived sweep for every `dm_put3` call site in both shapes.
- (b) Missing mutants: renderer loop at a literal 80 (overruns into margin/border and the next row; M25 is one byte, M15 is the composer); right border columns 638-639 omitted in TEXT rows (M8 covers margin rows only); left border omitted in text rows; `fits` using `>` for `>=` (14.1 tests 391 false and 512 true but not 392 true); frame drawn but `am_fb_rpi4_panel_attach` skipped when `!fits` (harmless, say so).
- (c) The twin of `main.c:3649` that M15 relies on is not specified anywhere (1.3 (b) is main.c only, not host-compiled): say where it lives.

**C-10. Cross-reference and consistency errors across the three documents.**
- A5.4 cites "spec 6.1" for the cut rule (this spec's 6.1 is the line function; it is 4.3, or R0564 spec 6.1). A5 H6 cites "spec 14.4" for the mutants (14.7).
- A5.2's constants list omits `AM_FB_PANEL_TEXT_H`, `_TEXT_IDX0`, `_TEXT_X0`, `_CELL_W`, which spec 1.1 defines; the ADR wins, so the ratified list is incomplete (D4.8 "spelled once").
- The Release Document scope (`R0575_Menu_Frame.md`, "In:") and `gate0_research.md` section 4 name `am_fb_panel_show` as touched; spec 1.4/3.2 leave show unchanged and touch `am_fb_rpi4_panel_attach` plus a new function. Authority order puts the Release Document above the spec: update it. Gate 0 also cites Q4 (a) at `:421` (ADR `:422`).
- A5's Amends table omits annotation rows for text that carries the changed figures: D6.5's note (`0086:186`, "2 + 78 = 80"), A1 Context cost (`:539`, 128 covered lines) and row 19 (`:650`), A3 Context 8 (`:903`). Annotate or declare them historical.

## NOTES

**N-1. Smallest Correct Change: a simpler frame was not weighed.** A5 draws the 8 frame index rows once at attach through a new function, adds an invariant (T-FR-FRAME), and makes a `[wiring]` writer of rows inside `buf`, which `am_fb_rpi4.h:143-150` tags `[render]` (one-writer-per-word, N-11); the header comment needs the exception. The rejected alternative "every show" (21-47 us once at open, next to a 170-375 us open render) is weak, and "text rows 0 and 15 own frame index rows 0-3 and 132-135, written by `fb_panel_draw_row`" is not listed: no new function, no new writer, no invariant, at +6 % on a full render (still inside D4.6's order). The attach design may still be right; record why.

**N-2. Asserts.** Spec 1.3 (a) `W == COLS*CELL_W + 2*PAD` and (c) `COUNT_LAST == COLS-2` restate their own definitions. A consistent wrong pair (COLS 77 in both headers) passes every assert except T-FR-GEOM. Add literal pins (`W == 640u`, `H == 272u`, `TOP == 120u`, `IDX_H == 136u`, `BYTES == 87040u`, `COLS == 78u`). `AM_FB_PANEL_TEXT_X0` duplicates `PAD`.

**N-3. Rule 3 and CMake.** Spec 1.4 calls the CMake insertion points disjoint; R0573 appends 70 lines at `CMakeLists.txt:4448` and 23 in the `verify` list (`:5441`); "appended after R0573's block" is adjacent. Harmless because Gate 3 follows the merge; reword.

**N-4. Sitting plan.** Consistent with his answers (one image, no card edit, Workbench then Spooky Town) and with minimal board runs. Add: the reader should compare boot 2's open windows against R0572 boot 1's (C-4); say what a failing look means (frame clipped or invisible).

**N-5. Gaps stated, acceptable.** Frame look on his screen (spec 16); 640 fallback and non-EXT composer host-only (R-FR-NONEXT); previews were made by the old driver plus a Python frame (`preview_frame.py`), so the independence of oracle (a) from the Gate 0 script should be kept (write the Gate 3 oracle from spec 2.1, as 14.2 says). Spec 1.4/6.1 cite `fb_on_line_panel` as `:1056-1122`; it ends at `:1111`.

## Checks that passed
- Geometry: 640x272 = 624 + 2*8 by 256 + 2*8; index rows 1+3+128+3+1 = 136, text row r at 4+8r, last text index row 131, bottom margin 132-134, border 135; BYTES 640*136 = 87,040; buffers 174,080 (+10,240); cell 16*78 = 1,248 (-32); net +10,208. TOP 120 = (512-272)/2; rows 120..391; lines 120/2+44 = 104 and 391/2+44 = 239 (136 lines); source row (top-120)>>1 max 135; LACE parity inside with TOP and H even; `fits` third term 392; both grants (672: columns 16..655, text 24..647; 640: 0..639).
- Columns 78 = (640-16)/8; thresholds: list 76 (cut: 75 bytes in cells 2-76, substitute 77), with mark 66 (65 bytes, 2-66, cut 67, mark 68-77), drive row 73; count `AM_DM_COLS-2` = 76 matches `dm_put_dec_right` inclusive semantics (base 78 of 80, one blank cell); help rows 72/59, tab row 43, row 1 messages all <= 78. Both `78u` at `am_disk_menu.c:627, 753` and every `[80]` spelling in `src/` (`am_disk_menu.h:206,217,228`; `.c:441,464,482,519,588,739`; `am_fb_rpi4.h:557,561`; `.c:1227,1250,1256`) found; `main.c:3649` holds with 78/16/10; `ks_menu_step` 3972-3989 already macro-wide; no other panel geometry in `src/`, `tools/`, `tests/*.sh`.
- Cost: 136/128 = 1.0625 gives +361..398 and +181..228, i.e. +21..23 and +11..13 us; 1,894 = 5,000-3,106; 23/1,894 about 1 %; frame draw 10,240 stores = 21-23 us at x1, 42-47 at x2; variant 2 +14,592 B; variant 3 ink 326/418/310 (56+0+242+28 etc.).
- Citations opened and true: `am_fb_rpi4.h:83-85, 111-118, 115, 116, 125-134, 150`; `am_fb_rpi4.c:1045, 1078, 1095-1096, 1145-1171 (attach), 1160, 1285/1324 (draw_row), 1376`; `main.c:1853-1855, 3649, 3972-3989, 5134`; ADR lines `:151,152,153,159,161,340,422,628,743,761-765,797,828`; `gate5_freeze.md:33-35`; A4 at `r0573-gate0:0086:1101`; previews and `thresholds.txt` present. `run_dump.sh` asserts the 78u substitution applies twice.
- A4 overlap: letter A5 correct (A4 RATIFIED, placed on r0573); A4's rows (D1.1, D1.6, D2.x, A3.11) disjoint from A5's; `git diff main r0573-gate0` touches no `am_fb_*`, `am_disk_menu.*`, only `ks_on_status` in `main.c`.
- His answers match the drafts: V1, border white = palette index 1 (`AM_FB_PANEL_FG`, no new colour), 6 px margin, no new build option with rollback `kernel8-r0572-shipped.img`, two boots (Workbench, Spooky Town).
- `fb_on_line` and `fb_on_line_panel` are not edited; the closed path is unchanged; OFF-image identity is an obligation with a script on R0572's pattern (not claimed as done); No Magic: all new constants are his numbers or derived and spelled once.
