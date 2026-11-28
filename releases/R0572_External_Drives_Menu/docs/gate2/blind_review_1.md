# R0572: blind Gate 2 review, attempt 1


- **Input:** `r0572-gate0` at `a60b294d`, from a `git archive` into `/home/francesco/aminds-build/r0572-g2-review1/tree/`; R0571's ratified texts from `14beab0c`.
- **Record:** committed by the coordinating session from the reviewer's final message, 2026-11-25.
Reviewer: Claude Sonnet 5.5 (claude-sonnet-5-5), read-only, blind (no session context).

**Read.** All of the following, in full or in the cited parts:
- Under review: ADR-0086 A3 draft, ADR-0091 A1 draft, spec rev 3, sitting_plan, ratifica, `risposte.md`.
- Release context: the Release Document, the two preview PNGs, `render_preview.py.txt`.
- R0571's ratified ADR-0092, spec 6.1-7.4/9.3 and `gate2/risposte.md`.
- Governing texts: CLAUDE.md, ADR-0086 (D3-D7, A2), ADR-0091 (D3, D6), Roadmap v2.4 §9B, the state file's P3 rows.
- Code: `am_fb_rpi4.{c,h}`, `am_disk_menu.{c,h}`, `am_menu_font.{c,h,txt}`, `gen_menu_font.py`, `main.c` (`ks_menu_step`), `am_machine.{c,h}`, `am_drive.{c,h}`, `am_bus.c`, the CMake blocks, `check_component_observation.sh` R16, `check_cck_structure.sh` header, `check_fb_on_line_identity.sh` header.
- Primary sources: AHRM nodes 019B, 018F, 0114, 004D, 01AA, 017A (hashes checked for 019B and 018F).

Recommendation: PASS WITH CONDITIONS

## BLOCKING
None. Every citation I opened carries its claim (see "Checks that passed"). The conditions below are all fixable in the texts before ratification.

## CONDITIONS

**C-1. The computed default is broader than its stated rationale.**
- `adr_0091_a1_draft.txt:58-62` turns AMINDS_EXT_DRIVES ON for every Kickstart-ROM image except the calibration image (and USB_HOST). `:97-98` rejects an unconditional ON because it "would turn it on ... in the research and bench images".
- The proposed rule does exactly that. CORE0_PROBE, CORES_K, USB_PROBE, ENGINE_PROFILE, NO_MUSIC and the other bench images all get +8.2 MB .bss and the XD machine.
- AMINDS_SMP_CORES (`CMakeLists.txt:270-288`) excludes those options explicitly. The menu default (`:320-326`) does not, and it is the precedent here.
- Fix: choose one. Either add the research and bench deny terms as SMP_CORES does, or correct the Alternatives text, list the affected image families in the spec 9.3 sweep, and put the choice on the sheet.
- Also say why USB_PROBE (R0567) is not a deny term when USB_HOST is. Only USB_HOST is analysed.

**C-2. D7 a is reinterpreted, and the sheet states the stronger promise.**
- His D7 a option reads: "si può ricostruire l'immagine precedente dai sorgenti".
- A1.3 (`:68-69`) and spec 10.1 deliver only "R-OFF equals B-OFF". The shipped file is explicitly not rebuilt, because its AM_BUILD_ID differs. A1.3 marks this [CONV].
- `ratifica.txt:26` tells him instead: "la build dà l'immagine di oggi byte per byte".
- Fix:
  - Say on the sheet that the identity is OFF-build against base-build, not against the file.
  - Add it as a session choice with an "if refused" line.
  - Strengthen the proof by showing that B-OFF built at the r0569 commit differs from `kernel8-r0569-shipped.img` only in the build-identity bytes (`cmp -l` limited to those offsets).
  - Add the same caveat to A3.12.

**C-3. The blink rate arithmetic is wrong.**
- `adr_0086_a3_draft.txt:128` and spec 6.4 (`:292`) say "changes every 4 fields = 79.9 ms, about 6.3 changes a second".
- 79.9 ms between changes is 12.5 changes a second. The full LIT-WRITE-LIT cycle is 8 fields, about 6.3 blinks a second.
- His D2 a ("cambia ogni 4 quadri (circa 6 volte al secondo)") is consistent only if "6 volte" counts cycles.
- Fix: write "half-period 4 fields, 12.5 changes/s, 6.3 blinks/s" in A3.10, spec 6.4 and the sheet (`ratifica.txt:20`, `sitting_plan.txt:67`). State that the implementation reads his answer as a half-period of 4 fields.

**C-4. Stale texts contradict rev 3, against the authority order (Release Doc above spec).**
- `R0572_External_Drives_Menu.md:23,37` still say "three glyphs at 0x01-0x03".
- `ratifica.txt:4` and `:108` ask him to ratify "la specifica (revisione 1)"; the spec is revision 3.
- `adr_0086_a3_draft.txt:3` says "DRAFT revision 1".
- Fix: bring all three to rev 3 before the sheet goes to him.

**C-5. The render-cost claim does not match the code.**
- A3.5 and spec 7.4 (`:319`) claim "one compare per cell, at most 80 a row".
- In `am_fb_rpi4.c:1263-1267`, `fg` and `bg` are chosen inside the loop over the 8 index rows and then over the cells. A per-cell code test placed there runs 640 times a row.
- Fix: either hoist the choice out of the ir loop, with the `#ifdef` keeping OFF's loop text byte-identical, or restate the cost as 640 compares a row. Keep the "under 1 us" figure as [HYPOTHESIS] with boot 1 as its test.

**C-6. Test and mutant gaps (spec 14).**
- (a) Missing mutant: `am_fb_panel_set_row` ignoring the span in its diff. When only the selection moves, row 0's cells are unchanged, so only the span marks it stale. That is the most likely real defect; 14.6(d) has the assertion but M8-M33 have no mutant.
- (b) Missing mutant: `now < last_write` (a stamp in the future) treated as written. It is in 14.5(b)'s table but no M-n kills it.
- (c) Missing mutant: the USB_HOST deny term dropped from the default. M26 and M27 do not cover it.
- (d) 14.3 T-XD-IDENT demands cell-for-cell equality with R0569's composer "for names 0 to 255 characters". The new mapping of name bytes below 0x20 to 0x7F changes cells. List it among the declared differences, or restrict the names to printable bytes. 14.6(c) already covers the pixels.
- (e) 14.5(b) and (d) test logic that spec 6.4 puts in `main.c`. State where the form function lives. Either put it in the pure group of the menu unit, or specify the `extract_menu_driver.sh` extraction. Spec 4.3 reads the light also when `g_panel.want` is set and the state is CLOSED (the closing field), so (d)'s "call count 0 with the menu closed" must say "in fields where state is CLOSED and `want` is clear".
- (f) 13.1 must list the new host-group reads of the view (`u[k].conn` and `u[k].place` in `dm_key`) in R4's cross-group read list. Only `tab` in `drv_poll` is named.

**C-7. Sitting plan.**
- (a) Boot 3 says the shas of DF0's Workbench copy and of NAME "non devono essere cambiati". Workbench 1.3 may write DF0, and AmigaDOS may write a mounted NAME.
  - Say beforehand what a change means: information, a FAIL, or an invalid boot.
  - If DF0 is written as well, two drives were written and R-XD-PERSIST was touched against his D6 a. Declare that this is not read.
- (b) `sitting_plan.txt:111` says "l'avvio 1 va riletto". Write "ripetuto" if a repeat is meant.
- (c) `sitting_plan.txt:99`: "il log non parte dal banner" is ambiguous. ADR-0092 D3 prints the SD lines before the `[R0449 KS]` banner. Name which banner.
- (d) Boots 2 and 4 are replayed by `refexport_xd` (ADR-0092 D8.4) because the capture carries an `[XD]` line. The plan names neither that exporter nor its build directory and `--version` check. R0564's sitting named `build-r0564-cmp`.
- (e) Rule L is read on the DF0 profile only (boot 1). Boot 3 runs the DF1 profile (+2.31 % host cost) with no rule-L reading. Say that this is intentional, since the shipped default has no external drives.

**C-8. The owner's sheet misses A1's choices and states an inference as fact.**
- `ratifica.txt` item 5 says the hash image H and F "hanno i drive acceso di serie". The A1.2 reason for H (`:61`) is [INF], from the acceptance's DF1 row. It is not on the sheet as a choice with an "if refused" line.
- Other A1 session choices are also unmarked:
  - the entry returns `now_cck`;
  - the hot loop is compared OFF against ON on one tree, not against B;
  - the banner token's position;
  - the status-line field of spec 9.4.
- Fix: add (A1-i...) entries, each with what changes if he refuses.

**C-9. Hot-loop script conflict.**
- ADR-0092 D9.3 says R0571's `hotloop_r0571.sh` builds with `-DAMINDS_DISK_MENU=OFF` on both sides. Spec 11.1 and A1.4 require the menu ON in both.
- The edit to another release's script, or a new R0572 script, is not in spec 13 or 1.2.
- Fix: name it.

## NOTES

- **N-1.** `gen_menu_font.py` COUNT is at `:38`, not `:43` (spec 8.1, `:333`). The cited range `:8-14` is right.
- **N-2.** Roadmap v2.4 §9B Scope still says the light is "one cell". His b supersedes it. Add a row to the A3.15 table, since the Roadmap is non-normative.
- **N-3.** Spec section 7 is out of order: 7.4 comes before 7.3 (`:312` against `:322`).
- **N-4.** No log print is specified for the menu's REFUSED_INDRIVE and REFUSED_IDENT. The sitting does not need one. A print would help later readers.
- **N-5.** The spec 9.3 sweep is left wholly to Gate 3. 86 scripts reference the board toolchain. Require the inventory and its dispositions as Gate 3's first record, and name which verify-enabled tests build default images (for example `r0563_cck_structure`).
- **N-6.** A1.1's HYPOTHESIS that the drive's `now` equals `timing.cck` is largely REPO already. The `#else` branch passes `bus->timing->cck` to the drive (`am_bus.c:271-272`). Confirm the XD branch's `now` the same way.
- **N-7.** The write form on the selected tab differs from LIT by shape only (A3-xvii). That is disclosed and he approved the preview. Boot 3 row 6 is the right place to confirm it.
- **N-8.** Gate 3 stays on Sonnet for a release whose precedents (R0563 and R0565) failed rule L on code shape. The named escalation path is adequate. Record the model decision with Gate 1, as the spec says.

## Checks that passed

- **Owner answers.** All of D1-D7 and the follow-ups are honoured:
  - icon of two cells, six glyphs, tabs eleven cells wide;
  - orange write blink alternating with normal LIT, blue on the selected tab;
  - open on DF0;
  - `(in DFk)` mark;
  - preview approved before the sitting;
  - no two-drive write;
  - OFF builds as base (but see C-2).
- **R0571 consistency.** No clause of ADR-0092 is contradicted. D7.1a, D7.3, D7.5/D10.3, D9.3 and the "P3's obligations" list are consumed as written. R0571 spec 6.1 and 7.2-7.4 match spec 4.2 and 5.
- **Citations.**
  - Matching AHRM text, with the two sha256 values matching: node019B line 31, node018F lines 48-53, node0114, node004D, node01AA, node017A.
  - Matching code at the cited lines: `am_fb_rpi4.c:1226-1270`, `am_disk_menu.c` (185, 409-424, 446-543), `am_machine.h:745-766`, `am_machine.c:1202-1227`, `am_drive.h:166,236`, `am_drive.c` (619, 767-791, 918-940, 1236-1258), `main.c` (1731, 1834, 1840, 3181), `guest.c:1299`, `CMakeLists.txt:270-288/320-326/438/464-482/838`, `ff.c:2916-2917`, `am_disk_select.c:65-67`, `am_keymap.c:50-51`, `am_hostmap.c:18`.
  - Matching figures: the R0564 and R0565 rule-L figures, the +38,656 B and 8.2 MB .bss figures, 313 x 227 = 71,051, and the row widths of 72, 53 and 10 cells.
- **Layering.**
  - The light entry writes nothing, makes no model call, and is not in the hash. `motor` and `last_write_cck` are hashed (`am_machine.c:1625`), so a write would be visible to the state-hash test.
  - It is called only from `ks_menu_step`, once a field.
  - `fb_on_line` and the T-ID base function are untouched. The panel struct growth sits in `fb_on_line_panel`'s side, not in the base function.
- **Render rule.**
  - Names cannot produce 0x05 or 0x06. All name text goes through `dm_put3` and `dm_put`, and `AM_DM_CELL_CUT` is 0x7F.
  - Inverse handling by span and BAR row is consistent with the preview script.
  - I read the two preview PNGs: they match the spec's colour rule.
  - The six glyph bitmaps obey the declared column-7 exception and row 7 is empty.
- **Rule L.** Expected DIFFERS is handled per ADR-0023 D-A3.8 item 4, and boot 1 is the Spooky Town row. A failure returns the release to Gate 1.
- **Sitting.** Four boots, two kernels, one card edit. The writing boot is last. It matches Roadmap §9B's four-boot plan and his "minimo" rule. The kernel / nome log / esito table is present. INVALID handling follows his two-failures rule. The rollback folder is named.
- **Sheet.** (A3-i) to (A3-xvii) are all present with "if refused" lines.

## Not verified

- ADR-0090 D6.1's 741,376 B and the R0568 option and refusal form (not on main or in the tree).
- `docs/gate0_research.md`, `domande.md` and the Release Document's I1-I5 beyond the quoted parts.
- That no font file or image was opened while drawing the glyphs (a statement only the drafter can make; `font_compare.py` at Gate 3 is the check).
- Whether `check_cck_structure.sh` reads DIFFERS, the hot-loop explanation, and rule L on the board: all HYPOTHESIS by design.
- Whether the Python preview equals the C render pixel for pixel (T-XD-PANEL (e) does not exist yet).
- `tid_identity.py` behaviour under the +8.2 MB .bss; the 86 board-recipe scripts; Manifest §4.4 and §6.x beyond CLAUDE.md's summary.
- ADR-0084, 0071 and 0070 beyond what ADR-0086, 0091 and 0092 quote.
- WinUAE and vAmiga (not needed by the drafts).