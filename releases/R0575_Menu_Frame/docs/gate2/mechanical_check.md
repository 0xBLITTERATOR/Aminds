# R0575: Gate 2 mechanical check of revision 2

- **Who and how:** the drafting session (Sonnet 5.5), NOT a blind checker (R0572's mechanical check was a separate blind pass): every citation of the CHANGED lines re-opened by a script (`file:line` must contain the quoted text), every arithmetic redone in a script, every key number compared across the three texts, and a stale-text sweep by grep. The scripts' output is below, verbatim. A blind mechanical pass remains available to the coordinator.
- **Scope:** the changed lines of `docs/adr_0086_a5_draft.txt` (revision 2), `specs/menu_frame.txt` (revision 2), `docs/gate1/sitting_plan.txt`, `R0575_Menu_Frame.md`, `docs/gate0_research.md`, and the dated notes in `docs/gate1/`.
- **Base:** main 77355793 (R0573 is being merged into main in parallel; none of the cited source files is in R0573's diff: `git diff main r0573-gate0 --stat` names no `am_fb_*` or `am_disk_menu.*`).

## 1. Arithmetic (redone)
```
[PASS] ownership covers 136 index rows exactly once
[PASS] text row r=15 own rows 124..131 + margin 132..134 + border 135
[PASS] W 640 = 78*8 + 2*8; H 272 = 256 + 16; TOP 120; IDX_H 136; BYTES 87040
[PASS] lines 104..239
[PASS] A1 per-line cycles x 136 -> us 541280..596904 cycles; 360.9..397.9 us
[PASS] scaled computed 361..398; increase 21..23
[PASS] scaled measured 181..228; increase 11..13
[PASS] full render x1 181-199, x2 361-398
[PASS] row 0/15 render x1.5: 16-18 and 31-35 11*1.5=16.5,12*1.5=18.0,21*1.5=31.5,23*1.5=34.5
[PASS] render bytes 136*640=87040 vs 81920, ratio 1.0625
[PASS] margins: 5000-1756=3244; 5000-2375=2625; 5000-3106=1894
[PASS] percentages 23/2625=0.88, 46/2625=1.75, 23/3244=0.71, 46/3244=1.42
[PASS] memory: 2*87040=174080 (+10240); 16*78=1248 (-32); net +10208
[PASS] sizeof shift 175488-165312 = 10176 = 159*64, not a multiple of 4096 or 16384 2.48 pages
[PASS] A2.4's 0xC000 is a multiple of 64, 4096, 16384
[PASS] variant-2 +14592
[PASS] thresholds at 78: list 76/mark 66, drive 73; at 80: 78/68
[PASS] 12.3 (iii): N cut cell 77-lq; list row 77 / marked 67; name bytes 75 / 65; post at 78-lq..77
[PASS] 12.3 (iv): O cut 79-lq; post ends 79 vs 77
[PASS] dm_put3 call sites oracle thresholds: foreign 50, inserted 47, Inserting 68
[PASS] frame bytes avoided: 2*8*640=10240
```

The sizeof figures come from a scratch mirror of am_fb_panel_t (the member list of am_fb_rpi4.h:149-168, AM_EXT_DRIVES form), compiled with both constant sets: 165,312 and 175,488. It is a mirror, not the board ELF: Gate 3 confirms with nm -S g_panel (spec 8.1).

## 2. Citations (re-opened)
```
[PASS] src/hal/rpi4/am_fb_rpi4.h:111 has 'AM_FB_PANEL_COLS'
[PASS] src/hal/rpi4/am_fb_rpi4.h:144 has "The panel's state"
[PASS] src/hal/rpi4/am_fb_rpi4.h:150 has 'aligned(64)'
[PASS] src/hal/rpi4/am_fb_rpi4.h:116 has 'AM_FB_PANEL_IDX_H'
[PASS] src/hal/rpi4/am_fb_rpi4.h:84 has 'REQ_WIDTH_STD'
[PASS] src/hal/rpi4/am_fb_rpi4.h:85 has 'REQ_HEIGHT'
[PASS] src/hal/rpi4/am_fb_rpi4.h:557 has 'cells[80]'
[PASS] src/hal/rpi4/am_fb_rpi4.h:561 has 'cells[80]'
[PASS] src/hal/rpi4/am_fb_rpi4.c:1077 has 'top = win_row'
[PASS] src/hal/rpi4/am_fb_rpi4.c:1096 has 'AM_FB_PANEL_TOP'
[PASS] src/hal/rpi4/am_fb_rpi4.c:1160 has 'AM_FB_PANEL_TOP + AM_FB_PANEL_H'
[PASS] src/hal/rpi4/am_fb_rpi4.c:1045 has 'AMINDS_DISK_MENU'
[PASS] src/hal/rpi4/am_fb_rpi4.c:1111 has '}'
[PASS] src/hal/rpi4/am_fb_rpi4.c:1285 has 'fb_panel_draw_row'
[PASS] src/hal/rpi4/am_fb_rpi4.c:1324 has 'fb_panel_draw_row'
[PASS] src/hal/rpi4/am_fb_rpi4.c:893 has 'fb_on_line'
[PASS] src/hal/rpi4/am_fb_rpi4.c:1227 has 'cells[80]'
[PASS] src/hal/rpi4/am_fb_rpi4.c:1250 has 'cells[80]'
[PASS] src/hal/rpi4/am_fb_rpi4.c:1256 has 'cells[80]'
[PASS] src/hal/rpi4/am_disk_menu.c:487 has 'lp + ln + lq <= AM_DM_COLS'
[PASS] src/hal/rpi4/am_disk_menu.c:627 has '78u'
[PASS] src/hal/rpi4/am_disk_menu.c:753 has '78u'
[PASS] src/hal/rpi4/am_disk_menu.c:737 has '#else'
[PASS] src/hal/rpi4/am_disk_menu.c:820 has '}'
[PASS] src/hal/rpi4/am_disk_menu.h:51 has 'AM_DM_COLS'
[PASS] src/hal/rpi4/am_disk_menu.h:206 has 'out[80]'
[PASS] src/hal/rpi4/am_disk_menu.h:217 has 'out[80]'
[PASS] src/hal/rpi4/am_disk_menu.h:228 has 'out[80]'
[PASS] src/hal/rpi4/main.c:1853 has 'AMINDS_DISK_MENU'
[PASS] src/hal/rpi4/main.c:1855 has 'g_panel'
[PASS] src/hal/rpi4/main.c:3649 has 'AM_DM_COLS == AM_FB_PANEL_COLS'
[PASS] src/hal/rpi4/main.c:3973 has 'cells[AM_DM_COLS]'
[PASS] docs/adr/0086-disk-menu.md:186 has '2 + 78 = 80'
[PASS] docs/adr/0086-disk-menu.md:539 has '+3,980..4,389'
[PASS] docs/adr/0086-disk-menu.md:650 has '| 19 |'
[PASS] docs/adr/0086-disk-menu.md:903 has 'The cost frame'
[PASS] docs/adr/0086-disk-menu.md:978 has 'A3.12'
[PASS] docs/adr/0086-disk-menu.md:236 has 'What the option guards'
[PASS] docs/adr/0086-disk-menu.md:422 has '80 x 16'
[PASS] docs/adr/0086-disk-menu.md:628 has 'menu open'
[PASS] docs/adr/0086-disk-menu.md:743 has 'longest name on his card is 71'
[PASS] docs/adr/0086-disk-menu.md:761 has '78 characters'
[PASS] docs/adr/0086-disk-menu.md:151 has 'Geometry'
[PASS] docs/adr/0086-disk-menu.md:161 has "The panel's constants"
[PASS] docs/adr/0086-disk-menu.md:340 has '163,840'
[PASS] docs/adr/0086-disk-menu.md:159 has 'Memory'
[PASS] releases/R0564_Disk_Menu/docs/gate5_freeze.md:35 has 't = 120 -3,106 us, menu closed'
[PASS] releases/R0572_External_Drives_Menu/docs/gate5_freeze.txt:44 has '-2,375'
[PASS] CMakeLists.txt:4445 has 'r0572_identity'
[PASS] CMakeLists.txt:4447 has 'DISABLED TRUE'
[PASS] releases/R0564_Disk_Menu/tests/host/check_fb_on_line_identity.sh:21 has 'SHIPPED_SHA'
[PASS] releases/R0564_Disk_Menu/tests/host/check_fb_on_line_identity.sh:36 has 'not the shipped file'
[PASS] releases/R0572_External_Drives_Menu/tests/host/xd_menu_prologue.h:36 has 'set_row_span'
[PASS] releases/R0569_Disk_Menu_Long_Names/tests/host/test_dm_longname_swap.c:58 has 'cell[14]'
[PASS] releases/R0564_Disk_Menu/tests/host/test_dm_panel.c:10 has '128..383'
[PASS] releases/R0564_Disk_Menu/tests/host/test_dm_panel.c:255 has 'cells[80]'
[PASS] releases/R0572_External_Drives_Menu/tests/host/ref/am_disk_menu_r0569.c:17 has 'am_disk_menu.h'
[PASS] releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh:17 has 'may move'
```

Two citations were wrong in the first pass of this check and were corrected in the texts: the T-ID script's guard is at `check_fb_on_line_identity.sh:21` and `:32-47` (the spec said `:26-36`); `am_fb_rpi4.h:143-150` opens at 143 with `/*` and its words start at 144 (the range is right, the single-line probe was moved).

## 3. The same number in the three texts
```
[PASS] '10,176' in ADR=True spec=True
[PASS] '2,625' in ADR=True spec=True
[PASS] '3,244' in ADR=True spec=True
[PASS] '2,375' in ADR=True spec=True
[PASS] '104..239' in ADR=True spec=True
[PASS] '87,040' in ADR=True spec=True
[PASS] '174,080' in ADR=True spec=True
[PASS] 'T-ID' in ADR=True spec=True
[PASS] 'rows 0 and 15' in ADR=True spec=True
[PASS] 'D-A5-1' in ADR=True spec=True
[PASS] 'D-A5-2' in ADR=True spec=True
[PASS] 'A3.12' in ADR=True spec=True
[PASS] '+21..23' in ADR=True spec=True
[PASS] '1.8 %' in ADR=True spec=True
[FAIL] '2.625' in sitting plan=False
[FAIL] '3.244' in sitting plan=False
[PASS] '2.375' in sitting plan=True
[PASS] '-5.000' in sitting plan=True
```
The two FAILs are not defects: the sitting plan (Italian, his table) prints the READINGS (-2.375, -1.173, -1.756, -3.106 us, the -5.000 limit) and not the margins 2,625 and 3,244, which the ADR, the spec and the sheet carry.

## 4. Stale-text sweep (grep over ADR, spec, plan, domande, Release Document)
- `am_fb_panel_frame`, `T-FR-FRAME`, `TEXT_X0`, "10,240 stores", "If he prefers", "his choice", "R0572 image's ELF", "(:1056-1122)", "spec 14.4", "worst open-menu": no occurrence in the live text.
- "1,894 / 1.894": only in the dated corrections (docs/gate1/risposte.md, domande.md, question_check_gate1.txt, response_1.md).
- "wiring (": only in the ADR's Alternatives, as the rejected design.
- "spec 6.1": ADR A5.4 now says "the cut rule of R0564's spec 6.1, restated in this release's spec 4.3"; spec 4.3 says "spec 6.1 of R0564/R0569".

## 5. Text against text (read, not scripted)
- ADR A5.3 and spec 2.1/3: the ownership (row 0: index rows 0..11; rows 1..14: 4 + 8r .. 11 + 8r; row 15: 124..135) is the same; spec 1.3 asserts `12 + 14 x 8 + 12 == IDX_H`, checked above.
- ADR A5.7 and spec 7.3/7.4: the same baselines (R0564 boot 4: -1,173, -1,756 open; -3,106 closed; R0572 boot 1: -2,375), the same increments (+21..23, +11..13, 46, 1.8 %).
- ADR A5.8 and spec 9: no option; the images that change and do not; the A3.12 consequence; the rollback file.
- ADR A5.9 and spec 8: +10,176 B, line-aligned only, A2.4's argument not transferring.
- Spec 12.3 (iii)/(iv) against ADR A5.4 and spec 4.3: a list row whole to 76, cut at 77 (75 bytes in cells 2..76); with the mark whole to 66, the substitute at cell 67, the mark at 68..77.
- ADR Amends table against the ADR lines it names: D6.5 `:186` (2 + 78 = 80), A1.5 `:539` (128 covered lines, +3,980..4,389 cycles), row 19 `:650`, A3 Context 8 `:903`, D8.2's note `:236-238`, A3.12 `:978`, Q4 (a) `:422`, D4.4-D4.8 `:151,152,153,159,161`, `:340`, `:628`, `:743`, `:761-765`: opened above.

## 6. Result
All arithmetic PASS; all citations PASS after the two corrections above; no stale text found. One residual for Gate 3, stated in the spec: the sizeof figure is from a mirror (8.1), and the T-ID base for H is the H image built at the base commit (12.1), to be built then.

---

# Revision 3 (after Gate 2 attempt 2): mechanical check of the changed lines (appended 2026-11-29)

By the drafting session again (not blind). Scope: the changed lines of `docs/adr_0086_a5_draft.txt`, `specs/menu_frame.txt`, `docs/gate1/sitting_plan.txt`, `docs/gate1/risposte.md`, `domande.md`, `question_check_gate1.txt`, `docs/gate2/ratifica.txt`, `R0575_Menu_Frame.md`, `response_1.md`'s dated note, `response_2.md`.

## 7. Arithmetic and log facts (redone)
```
[PASS] open margins: 5000-1756=3244; 5000-1073=3927; closed run worst 5000-2375=2625
[PASS] shares of 3244: copy 0.71 %, worst field 1.42 %
[PASS] shares of 3927: copy 0.59 %, worst field 1.17 %
[PASS] shares of 2625: copy 0.88 %, worst field 1.75 %
[PASS] shares stated: 3244 -> 0.7/1.4; 3927 -> 0.6/1.2; 2625 -> 0.9/1.8
[PASS] D4.6 share restated: 181/2454=7.4 %, 398/2454=16.2 % (7.4-16.2); old 170/2454=6.9, 375/2454=15.3
[PASS] open interval: frame 1887 between 1747 (t=35) and 1997 (t=40): t = 35 + 5*(1887-1747)/250 = 37.8; 2789 between 2745 (t=55) and 2995 (t=60): t = 55.9
[PASS] non-EXT sizeof 165,248 -> 175,488 = +10,240 = 160 x 64; EXT +10,176 = 159 x 64
[PASS] 12.3 (iv): N last cell 77 of 78 and O 79 of 80; N post cells 78-lq..77, O 80-lq..79 (lq 0 and 10)
[PASS] 12.3 (iv): name bytes N 75/65, O 77/67
[PASS] inventory: 157 candidate lines, 16 files, 159 file lines (counted by grep -c and uniq in this session)
```

## 8. Citations and log lines (re-opened)
```
[PASS] logs/r0572_c1_f_spooky.log:150 has 'menu opened at field 1887'
[PASS] logs/r0572_c1_f_spooky.log:155 has 'menu closed at field 2789'
[PASS] logs/r0572_c1_f_spooky.log:149 has 't=35s frame=1747'
[PASS] logs/r0572_c1_f_spooky.log:151 has 't=40s frame=1997'
[PASS] logs/r0572_c1_f_spooky.log:154 has 't=55s frame=2745'
[PASS] logs/r0572_c1_f_spooky.log:156 has 't=60s frame=2995'
[PASS] releases/R0572_External_Drives_Menu/docs/gate4_record.txt:67-68 has "t about 37-56 s" (the cite is the two-line sentence)
[PASS] releases/R0572_External_Drives_Menu/docs/gate5_freeze.txt:44 has '-2,375'
[PASS] releases/R0572_External_Drives_Menu/docs/gate5_freeze.txt:43 has 'DIFFERS'
[PASS] releases/R0564_Disk_Menu/docs/gate5_freeze.md:35 has 'the same kernel as boot 1'
```
Also re-run in this session: `rule_l_reader.py` on `logs/r0572_c1_f_spooky.log` (75 windows; t = 35 -1,805, t = 40 -1,073, t = 45 825, t = 50 4,569, t = 55 3,236, t = 60 60, t = 110 -2,375; the other windows outside the open interval) and on `logs/r0564_c4_f_spooky_menu.log` (77 windows; t = 35 -1,173, t = 40 -1,756, t = 120 -3,106); the menu lines of both logs (R0564: opened 1502, closed 2557; R0572: opened 1887, closed 2789).
The window t = 35 of R0572's boot 1 (-1,805 us) lies before the menu opened (t about 37.8): a closed window, and not used.

## 9. Stale-text sweep
`grep` over the six texts for "2,625", "2.625", "t = 30-50", "probe-era", "159 lines", "both buffers", "10,208", "1,894": every remaining hit is (a) a labelled conservative reference or the plan's intended place, (b) a dated correction, or (c) the +10,208 B member sum (kept, with the sizeof figures beside it). The sheet, the ADR (Context 7, A5.7), the spec (7.4, 10.1) and the plan (boot 2) give the same R0572 reading: open from field 1887 to 2789, open worst -1,073 us at t = 40, run worst -2,375 us at t = 110 closed.

## 10. Result
All new arithmetic PASS; all new citations PASS (the gate4_record cite is the two-line sentence at :67-68); no stale text found.

