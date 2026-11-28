# R0572: Gate 2 mechanical check of revision 4

- **Record:** committed by the coordinating session from the checker's final message, 2026-11-25. **MC-1..MC-7 applied by the coordinating session** in the commit that adds this record (the cite at :820-821 added in ADR-0091 A1; spec 13.7/13.8 swapped; the Release Document's spec label; (A1-vi)'s line and the two grades on the sheet; the plan's header; M37 reworded). At spec :462 and on the sheet only the first quotation is used, so :817-818 stands there, as the checker says.

Checker: Claude Sonnet 5.5 (claude-sonnet-5-5), read-only and blind, on `r0572-g2-mech/tree` at 0758dc27.

Verdict: PASS WITH CONDITIONS

All C-1..C-9 and N-1..N-8 are applied, and none of the old wording survives as a live contradiction. The conditions are two wrong citations (MC-1, MC-2) and a stale or missing text in four places (MC-3..MC-6). All are text-only fixes.

Paths are relative to `releases/R0572_External_Drives_Menu/`. `CMakeLists.txt` means `src/hal/rpi4/CMakeLists.txt`.

| Item | Applied? | Evidence |
|---|---|---|
| C-1 narrow default | yes | The rule is spelled identically in `docs/adr_0091_a1_draft.txt:60-66`, `specs/external_drives_menu.txt:451-459` and `docs/adr_0086_a3_draft.txt:130`. The terms match CMake `:281-286` apart from the deliberate BOARD_HASH and SMP omissions and the added USB_HOST. M36 is at spec `:645`, the Alternatives are corrected at A1 `:107`, and the sheet carries (A1-i) with an "if refused" line. |
| C-1 departure (1): USB_PROBE not a deny term | partly | The ground is carried by `CMakeLists.txt:316` (the core-0 probe's image is "the shipped configuration plus the probe") and `:818` ("the probe image is the shipped configuration plus the probe"). The `[REPO]` claims about R0567-3 `:823` and the refusal with the core-0 probe (R0567-5) are correct. But the second quotation is mis-cited, see MC-1. |
| C-2 literal identity | yes | A1.3 (A1 `:71`), A3.12 and spec 10.1 (`:489-500`) give the recipe plus one flag, cmp-identical to `kernel8-r0569-shipped.img`. In `origin/r0568-gate0`, `identity_record_ef6613bc.txt` has the name at `:8`, the cmp and sha256 daf1645b at `:21`, and the matching F builds at `:38-39`. The recipe is `build_shipped_r0569.sh`, name r0569-f, Wb13_1.adf. A new script is named in A1-vii and spec 13.8, and the old [CONV] is withdrawn. |
| C-3 blink arithmetic | yes | A3 `:128`, spec 6.4 `:288-296` and sheet item 3 all say half-period 4 fields, 12.5 changes a second, 8-field cycle, about 6.3 blinks a second. The reading of "6 volte" is flagged [CONVENZIONE]. The `grep` for "6.3 changes" finds nothing. |
| C-4 stale texts | partly | RD `:23` is marked as superseded, A3 `:1` reads revision 4, and the sheet asks to ratify REVISIONE 4 (title, Testi, D1). RD `:3` still says "(revision 1)" for the spec, see MC-3. |
| C-5 hoist | yes | See the hoist check below. Spec 7.4 `:324-331`, A3 `:101`, sheet (A3-xvi) and M37 agree. |
| C-6 (a)..(f) | yes | M34..M36 are at spec `:643-645`, 14.3 has the name-byte difference (M39), the form function is in the pure group (6.4, 13.1, A3-xviii), 14.5 (d) is reworded, and 13.1 lists `u[k].conn` and `u[k].place`. |
| C-7 (a)..(e) | yes | Sitting plan `:74` (information, not FAIL), `:112` (RIPETUTO), `:100` (which banner), `:89-90` (refexport_xd, build directory, `--version`), `:95` (rule L on DF0 only). |
| C-8 | partly | (A1-i)..(A1-vii) are all on the sheet. (A1-vi) has no "if refused" line, see MC-4. |
| C-9 | yes | `tests/host/hotloop_r0572.sh` is named in spec 1.2, 11.1, 13.8 and A1.4. |
| N-1 | yes | `tools/gen_menu_font.py:38` is `COUNT`; spec `:341` cites it. |
| N-2 | yes | A3.15 row 5b is at A3 `:171`. |
| N-3 | yes | Spec section 7 now runs 7.1, 7.2, 7.3, 7.4. |
| N-4 | yes | Spec 5.2a (`:236`) and M38 at `:647`. |
| N-5 | yes | Spec 9.3 (`:472`) names the inventory as Gate 3's first record, with `r0563_cck_structure` as the example. |
| N-6 | yes | `am_bus.c:232` is `uint64_t now = bus->timing->cck`, `:255` passes `now` to `am_drive_word_boundary_ex`, and `:271-272` pass `bus->timing->cck`. |
| N-7 | yes | Sheet (A3-xvii) and sitting plan row 6. |
| N-8 | yes | The model decision is recorded in A3, A1, the spec header, RD and the sheet. |

**Check (1), USB_PROBE.** `CMakeLists.txt:316` and `:818` carry the ground, "the probe image is the shipped configuration plus the probe". The other refusals the text relies on also hold: `:823` for board-hash, `:826` for CORES_K and `:829` for the core-0 probe. The "undisturbed" quotation is not at those lines, see MC-1.

**Check (2), the C-5 hoist.** Today the `fg` and `bg` choice sits at `am_fb_rpi4.c:1265-1266`, inside the `ir` loop (`:1257`) and the `c` loop (`:1263`), so 640 times a row. The RULE rows `continue` before that point (`:1260-1262`). Computing 80 indices before the `ir` loop is consistent with this code.

For OFF builds the identity promise holds. `#else` keeps today's loop text, and the file has no `__LINE__` or `assert`. Spec 10.2 and 8.2 put the font's 102 glyphs under `#ifdef AM_EXT_DRIVES`.

**Sheet.** Every A3-i..xix and A1-i..v, A1-vii entry has an "if refused" line, and (A1-vi) does not (MC-4). It asks to ratify revision 4. Inferred items carry [DEDOTTO] or [CONVENZIONE] in their own entries. Two statements are still bare, see MC-5.

## New defects

- **MC-1. A citation does not carry its claim.** The quotation "the same boot shows the machine undisturbed" is at `CMakeLists.txt:821` (R0567-2). Lines `:817-818` carry only "the shipped configuration plus the probe". Fix the cite to ":817-818 and :820-821" in these places:
  - `docs/adr_0091_a1_draft.txt:68`;
  - `specs/external_drives_menu.txt:462`;
  - `docs/adr_0086_a3_draft.txt:130`, where only the first quotation is used, so ":817-818" is fine there;
  - `docs/gate1/ratifica.txt` (A1-i), where ":817-818" is also fine.
- **MC-2. Spec 13 is out of order.** 13.8 sits before 13.7 (spec `:559` against `:560`). Swap them.
- **MC-3. A stale revision label.** `R0572_External_Drives_Menu.md:3` says `specs/external_drives_menu.txt` "(revision 1)". Change it to "(revision 4)". The same line later says "texts at revision 2" and "revision 3", which are history, but the spec label is wrong.
- **MC-4. A session choice without an "if refused" line.** (A1-vi) in `docs/gate1/ratifica.txt` has no such line, and it has no grade (the status-line field). Append "[CONVENZIONE] Se rifiuti: nessun campo (R0570 C2-4 resta aperto)" or the equivalent.
- **MC-5. Two statements on the sheet carry no grade.**
  - Item 5, "F, H ... hanno i drive acceso di serie ... sono SPENTE le immagini di ricerca e di banco e quelle con la USB nativa", needs "[CONVENZIONE], vedi (A1-i), (A1-ii)". Response C-8 says the grade is carried here, and it is only in (A1-ii).
  - Item 3, "Spia letta e disegnata solo a menu aperto", needs a grade ([CONVENZIONE], his D2 or the spec 6.6 reference).
- **MC-6. A garbled header.** `docs/gate1/sitting_plan.txt:1` reads "REVISIONE 4 (... ; seguita da: bozza revisione 2, ... (rev. 3 ...)" with an unclosed parenthesis, and it suggests rev 4 is followed by rev 2. Rewrite it as "REVISIONE 4 (dopo il Gate 2 cieco, 2026-11-25; precedute da: bozza revisione 2, rev. 3: ...)".
- **MC-7. A mutant that kills nothing as worded (low).** M37 ("arrays not recomputed when only the span changes") has no cached state to go stale, because the arrays are locals computed on every `fb_panel_draw_row` call. Reword it as "ink and paper computed without the span term", still killed by T-XD-PANEL (d) and (d2), or drop it.