R0564 "The Disk Menu" - Gate 2, blind review of the Gate 1 specification
=======================================================================

Subject:   releases/R0564_Disk_Menu/specs/disk_menu.md (revision 1), worktree r0564-gate0 at 6a23d314
Authority: docs/adr/0086-disk-menu.md, revision 3, RATIFIED 2026-11-17 (every question (a))
Model:     Opus 5.5 (claude-opus-5-5). Effort: the session's reasoning-effort setting was visible to this
           reviewer as a low value (15); no Max configuration was observable. Not a Fable run.
Method:    read the ADR and the spec in full; opened the cited sources (firmware, bridge, port, kbd_input.c,
           main.c, am_fb_rpi4.{c,h}, smp_flip_cells.h, am_disk_select.{c,h}, am_disk_swap.h, CMakeLists, the
           structure checks and the R0525/R0529/R0524 harnesses); re-ran specs/verify_citations_gate1.sh
           (147 pass, 0 fail, same as the committed output); grepped tests/, tools/ and releases/*/tests for every
           symbol whose shape changes; disassembled fb_on_line in an F1 research ELF
           (/home/francesco/aminds-build/research-t10b-g-f1/aminds_rpi4_boot.elf). Nothing else was changed.

VERDICT: PASS WITH CONDITIONS (recommendation for Francesco's approval; no redesign; C-1..C-15 are spec edits,
C-14 also needs his decision before Gate 3 writes the panel constant).

-----------------------------------------------------------------------
BLOCKING
-----------------------------------------------------------------------
None. No spec resolution contradicts a ratified decision; every gap below has a local fix.

-----------------------------------------------------------------------
CONDITIONS (each with the exact fix)
-----------------------------------------------------------------------

C-1  An ADR rule is missing: the render must take the status row from the outcome.
     ADR D3.4 (0086:131): the render "takes the status row from the outcome whenever the outcome's seq is the
     request's, so it never draws `Inserting` for a request already answered (SAME, REFUSED_PENDING and
     REFUSED_HASH are answered at first sight)". The spec's composer gets only hv (polled at step 1, status
     INSERTING) and the view (spec 4.5 step 5, :293; 5.5 am_dm_row_text, :358; 6.6, :510). As written, a
     first-sight answer is rendered as `Inserting <name>` in the same ks_menu_step and sets `mark`.
     FIX: give am_dm_row_text the outcome word (or have ks_menu_step override hv.status) so that when
     (out>>16) == hv.req_seq the status row is the outcome's text (blank for ARMED/SAME) and `mark` is not set;
     add to T-MENU/T-SWAP: no `Inserting` row is rendered for SAME, REFUSED_PENDING, REFUSED_HASH at first sight.

C-2  The ON/OFF partition contradicts itself, and the gesture's call discards the value it needs.
     4.5 (:263) puts "all" new main.c objects, g_df0_drive included (:267), under AMINDS_DISK_MENU; 9 (:567)
     and ADR D8.2 (0086:217) make g_df0_drive, ks_disk_swap's outcome and the restore rule unconditional.
     4.5 (:270) writes `(void)ks_disk_swap(&g_machine, want);` and in the same sentence applies D7.6 to its result
     (also 4.5 step 4, :292). The "shared rule" has no name or placement.
     FIX: (a) state the unconditional set exactly: g_df0_drive and its writers at the boot and in
     ks_swap_boundary; the gesture's `prev`; one named static (e.g. ks_dm_apply(prev, outcome)), outside the
     option; only ks_menu_step, the panel and the menu's prints under it. (b) Gesture block:
     `o = ks_disk_swap(&g_machine, want); ks_dm_apply(prev, o);` (hash branch: ks_dm_apply(prev, REFUSED_HASH)).
     (c) Put am_dm_outcome_t and am_dm_drive_t in a header the OFF image and old harnesses can include without
     the menu unit (e.g. src/hal/rpi4/am_disk_outcome.h), or state that am_disk_menu.h is included
     unconditionally by main.c.

C-3  How `prev` is kept and restored is not specified.
     am_disk_select exposes init/add/set_current/event/take only (src/hal/rpi4/am_disk_select.h:74-97); there is
     no index getter or setter. The spec saves `prev` "before am_disk_select_take advances current" (:292) and
     "restores current to prev" (:291-292), and the names callback reads am_disk_select_t (:361, :510).
     FIX: say it: `prev` is the index read as kbd_input_disk_select()->current (the existing main.c access
     style) and restored by am_disk_select_set_current(s, s->name[prev]), or add am_disk_select_index() /
     am_disk_select_set_index() to 6.3 with T-CAT cases. State how entry(i) and count are read (members or
     accessors).

C-4  ks_menu_step in the hash image names objects that do not exist there.
     g_swap and every am_disk_swap_* call are compiled only without AMINDS_BOARD_HASH (main.c:1803-1811,
     :2779-2921); spec 4.5 step 2 tests am_disk_swap_busy first (:287) and step 2 uses am_disk_swap_fields as the
     field counter (:286), and the view's busy is am_disk_swap_busy (:245); 4.5 says ks_menu_step is compiled
     in the hash image (:281). Also am_disk_swap.h:80 documents `fields` as "used for prints only".
     FIX: specify the hash form: busy = 0 and view.busy = 0; SAME tested first (CATALOGUED and index == current),
     every other request REFUSED_HASH at first sight; no bound counter. Use a ks_menu_step-owned field count
     (incremented once per ks_menu_step) for the 6-field bound in every image, not the swap unit's counter.

C-5  A request left posted by RESET can be overwritten, and its take is mis-counted.
     5.3 (:336-340): RESET while inserting closes with the request still posted. Nothing stops F12, then Return,
     from writing a new `req` (one word) while the first is untaken or unanswered - an untaken request silently
     withdrawn, against D3.5 (0086:134) and Alternatives (0086:308). And ks_menu_step waits for a published
     `Inserting` frame (step 3, :291) that a closed menu never latches (6.4: row_latch_* recorded only when the
     panel is shown, :488), so the take falls to the 6-field bound and counts dm_take_late, which is
     R-DM-STOPFRAME's trigger (0086:373). D3.5 says ks_field "takes it after /KBRST" (0086:135).
     FIX: (a) host group: while (req>>16) != (out>>16), Return posts nothing (a reopened menu shows the
     INSERTING status); (b) driver: a pending request seen with hv.state == CLOSED is taken at first sight, not
     counted as late. Add both to T-MENU and T-SWAP.

C-6  A device detached while the menu is closed can be re-pressed at the next close.
     5.2 (:318) updates btn_wire/sw_wire on BTN/SW in every state but clears a class's word on a DEV_STATUS
     detach only while open (:320). A mouse unplugged with a button held while closed leaves btn_wire non-zero
     (the model clears its own state, src/machine/am_pointing_model.c:315-326); open then close pushes that BTN
     again: the hazard D2.5 names ("so the close never re-presses a button on a device that is gone",
     0086:114).
     FIX: a detach clears its class's wire word in every state (a refinement of D2.5). Add the closed-state case
     and a mutant to T-FILTER.

C-7  Harnesses the change breaks are not all named (F-1 is incomplete).
     R0529's three C harnesses compile the extracted ks_disk_swap and ks_swap_boundary
     (CMakeLists.txt:2419-2432; test_swap_seq.c:172, test_swap_diff.c:299, rom_crossing.c:127-132). That text
     will name am_dm_outcome_t, AM_DM_OUT_* and g_df0_drive, so all three fail to compile. 10.3 (:609) names only
     the extractor and the mutants. mutate_swap_observation.sh:150 (S20) matches the gesture block's literal text
     `ks_disk_swap\(&g_machine, want\);\n#endif`, which C-2 changes. tests/check_board_hash.sh (7)
     (:252-254) needs the hash branch to contain no `ks_disk_swap(`, so the restore function's name must not
     contain it. test_am_hid_report's include path is only firmware/rp2040/include (CMakeLists.txt:3030-3035).
     If am_hid_report.c includes am_hostmap.h, which includes aminds/am_packet.h (2.1, :44), that target needs
     ${CMAKE_SOURCE_DIR}/include, or AM_HOST_NONE must move to am_hid_report.h.
     FIX: add all of these to 10.3 with their amendment: extract_swap_driver.sh also emits the g_df0_drive
     definition line (as it emits g_ks_card); the three harnesses include the outcome header of C-2 (c);
     S20's pattern is updated; the restore name is checked against (7); the include path or the macro moves.
     (Checked and unaffected: R0525's extract_new_driver.sh reads ks_disk_swap from its pin, :23-30; its mutate
     scripts use a return-type-agnostic inject, mutate_disk_observation.sh:77-83; R0524's head-port copy,
     CMakeLists.txt:2337-2346; check_pointing_integration.sh (4) and :129; check_input_integration.sh:168;
     check_uart_overrun.sh (3)-(6); R0479's test_disk_select.c, which uses the macro, :172-178.)

C-8  The boot's facts cannot be reached by the named tests.
     T-CAT (:590) and T-SWAP (:594) must show the sort before the boot lookup, FOREIGN or CATALOGUED from the boot,
     and EMPTY after a failed boot load (ADR :340, :349). The boot is ks_storage_load (main.c:1913, the walk
     :2018, the load :2020, the lookup :2033, the insert :2046-2062). It is not in T-SWAP's extraction list, and
     test_dm_catalogue.c links am_disk_select.c only.
     FIX: either factor the boot's catalogue step and drive-word decision into one small extracted static
     (extracted by T-SWAP), or add a row (13) clause pinning, inside ks_storage_load, the order
     am_storage_list_each( -> am_disk_select_sort( -> am_disk_io_load( -> am_disk_select_set_current(, with
     g_df0_drive written only after the insert's success test. State which.

C-9  Two pass rules have no defined comparator.
     T-PANEL "closed: every row's bytes equal today's fb_on_line's" (:591). After Gate 3 edits the file,
     "today's" no longer exists in the tree. FIX: pin the base am_fb_rpi4.c (blob at a2b1e900, sha256), as T-OLD
     pins the bridge, and build it through R0550's common.sh beside the new file.
     T-ID (:593): fb_on_line is a leaf today (no frame record in the F1 ELF at 0x809d0). The board builds at
     -O3 -flto (src/hal/rpi4/CMakeLists.txt:76-77). FIX: write the call as a tail call in the source and list
     the permitted delta exactly: the panel_top_x load, eor, sub, cmp, b.cc, the argument moves into x0-x6 and
     `b fb_panel_line`. Treat a new frame record (stp x29, x30) as a T-ID failure, i.e. the Gate 1 return
     (0086:343). Accept exactly one symbol matching `fb_on_line` or `fb_on_line.*` (LTO suffixes).

C-10 The new check row contradicts the counter read, and the status tokens have no names.
     5.6 pins "the cross-group reads exactly one: am_disk_menu_drv_poll" (:365). But am_disk_menu_counters
     (5.1, :311) is a read of [host] members called from main.c's status line. §11 boot 1 relies on `dm_orphan`
     (:623), and no token is defined anywhere.
     FIX: either fold the counters into am_dm_hostview_t, or name am_disk_menu_counters in the row as the one
     diagnostic read (precedent: main.c reads kbd_input_bridge()'s counters, main.c:2483-2492). Name the tokens
     (e.g. dm_opens dm_withheld dm_released dm_dropped dm_orphan dm_take_late) and their place, after
     kbd_host_reserved, under the option.

C-11 Some constants are spelled twice, and a struct has no clear home.
     AM_DM_ROWS/AM_DM_COLS (4.1, :207) and AM_FB_PANEL_ROWS/AM_FB_PANEL_W (6.2, :408-414) both spell 16 and
     80/640, against A3.D10's rule. am_fb_panel_t uses AM_DM_ROWS/AM_DM_COLS (:464), which makes the fb driver
     depend on the menu header. 6.4 places the type "in am_fb_rpi4.c", yet main.c defines the object (:477).
     FIX: one definition in am_fb_rpi4.h, with the menu header's derived or _Static_assert'ed against it;
     declare am_fb_panel_t in am_fb_rpi4.h.

C-12 The latch does more than the ratified text says.
     ADR D4.3 (0086:142) and ADR-0084's applied annotation (docs/adr/0084-flip-core.md:311) say: two core-0
     words, plus one load and one store of `head` on the first `Inserting` latch. 6.4's latch (:482-488) stores
     latches, back, swap_pending, panel_top_x, panel_buf, mark, row_latch_n and row_latch_head, and computes
     `fits`. The substance holds: core-0 words only; no core-2 load, clean, mailbox, UART, wait or machine
     write. The count does not.
     FIX: either shrink the latch to match (compute `fits` at attach; count `latches` only with `mark`), or
     record a dated correction of the description at 0084:311 and in ks_cut's contract comment (main.c:2086).
     This is not a decision change.

C-13 With the option OFF, the sinks get two definitions each.
     3.4 (:193): "without the option ... the three sinks are today's bodies" means #if/#else duplicates.
     check_input_boundary.sh (2) reads the first match only (fbody, :82, :121). check_component_observation
     R4b reads raw text.
     FIX: one definition per sink, with the filter call inside `#ifdef AMINDS_DISK_MENU` in the body. State check
     (2)'s amended expectation as that raw-text call set (filter and push; sink_host: the menu's host entry).

C-14 The palette (F-3) needs his decision before Gate 3.
     Q11 (a) says "cited from the RKM at Gate 1" (0086:420), and that cannot be met as found. Section 8's
     fall-back (2), an observation read from the host model, is a change to the terms of his answer, so it is
     his.
     FIX: put the choice to him before Gate 3 (cite, observe, or another palette under Q11 (b)). Before calling
     it "no source", widen the recorded search to the ADCD 2.1 Includes_and_Autodocs and the AHRM guides: the Q16
     record says those were not searched for its own question (sources/intuition_keyboard_pointer.md, §6 last
     item). Repair §8 item 1's broken sentence (:544).

C-15 The codec copy is missing a constant the applied annotation names.
     Spec 3.1's s6 bullet (:123) adds the enum and the bound only. The ratified annotation in the contract says
     the codec copy gains `AM_PKT_HOST_MENU 0x10u` too (docs/adr/packet_contract_rp2040_pi.md:133).
     FIX: add it to the s6 text.

-----------------------------------------------------------------------
NOTES
-----------------------------------------------------------------------

N-1  The citation script reproduces: 147 pass, 0 fail. Spot checks beyond it agree: am_hid_report.c:53-66,
     :148-169; am_kbd_state.c:6-14; firmware main.c:280-284, :387, :496-497; am_input_bridge.c:37-45, :90-100,
     :145, :189-203; am_input_port.h:105-115; ks_disk_swap's return sites (main.c:2798, :2812, :2834, :2850,
     :2863); ks_field's gesture block :3014-3037; am_disk_io_publish :3049; fb_on_line :904-1037;
     fc0_t.head (smp_flip_cells.h:49); ks_cut :2089-2100; gov_present_gated :1419-1462; the key codes
     (am_keymap.c:32-33, :93-96).

N-2  F-8 is false. `git show 1f2ce421:docs/adr/0086-disk-menu.md` line 3 already reads "RATIFIED by Francesco
     2026-11-17". Drop F-8.

N-3  F-1..F-9 are all refinements; none changes a ratified decision. F-3 is the one that needs his word (C-14).
     G1-9 (default ON in every Kickstart image but calibration) refines D8.1 and D8.3. G1-3's no-second-
     constructor reasoning is sound, and check (4)'s prefix still matches (check_pointing_integration.sh:122).
     G1-2's stated reason is partly wrong: am_hid_report_init does not clear the struct, it sets three fields
     (am_hid_report.c:17-29). The choice still stands on one call site against three.

N-4  §8 and Q16 are consistent with No Fabricated Knowledge. No colour value is supplied. The two repository
     values are labelled observations (R0462 kickstart_host_run.md:100-101; R0540 gate4_board_sitting.md:79).
     UNSET fails the build. Q16 is left open, not assumed. Suggestion: Q16's V34 question can be settled the
     way §8's fall-back (2) settles the palette, by a validated observation on the host model: Workbench 1.3,
     Amiga + cursor key events, the pointer position read before and after.

N-5  Determinism and the Oracle hold. Nothing in src/machine/, reference/ or tools/refexport changes. No machine,
     exporter or oracle file includes am_packet.h, am_input_bridge.h or am_input_port.h (grep). The frame-hash
     tap stays fb_on_line's first statement (am_fb_rpi4.c:904-910), and the per-line test comes after it.
     With the menu never opened, `owned` is empty, so the filter passes everything, and host_step only
     consumes. The withheld events are never recorded; the pushes are (record sink inside the port). The
     gesture's sorted order and restore rule change every image (D8.2, ratified under Q10/Q15).

N-6  Caps Lock is never owned in the prototype: the Caps test comes before the owned update
     (filter_proto.c:130). Say so in 5.2, whose order of clauses reads the other way (:320). P2 would catch the
     error, but the spec should not leave it to the test.

N-7  vs_poll runs in ks_drain and the paced loop (main.c:1556, :2700), not in hal_wait_cb (:399-403). In the
     not-started, calibrated-vsync fallback, the deferred flip of the `Inserting` unit may not happen before
     the load's stop. So D7.3's "never early" does not hold on that path. It is a fallback only; record it
     under R-DM-STOPFRAME.

N-8  The first render after an open uses hv.cursor before awaiting_view resolves (5.3, :330), so for one field
     the cursor can be stale. The driver, having just written the first view, could render with view.place.

N-9  kbd_input_poll runs about 28,000 times a second (kbd_input.c:197). host_step's closed path should be one load
     and one compare. Boot 2 measures it, as does the longer status line: the 305-character line already spins
     26.5 ms (check_uart_overrun.sh, (6) comment).

N-10 Boot 1's "dm_orphan 0" (:623) must carry D2.10's qualifiers, "no SEQ gap and no refusal" (0086:119). After
     a gap, the bridge still emits the physical BREAK (am_input_bridge.c:109-111) for a code the recovery already
     released, so orphan > 0 without any menu fault.

N-11 am_fb_panel_t's swap_pending and mark are each written by both the render and the latch (6.4). These are two
     core-0 contexts in program order, so it is safe, but it is not the one-writer form D3.4 uses for the menu
     unit. Document it, or use a sequence number.

N-12 check_audio_lazy_structure.sh (d) also needs: release_held's out_codes clear, any memcpy in the sort's swap,
     and the "53 rows" literal (:356).

N-13 A FAT directory cannot hold two names that differ only in case, so the sort's byte-exact tie-break never
     fires. It is harmless.

N-14 The underscore must sit in row 6 under D5.3 (2)'s rule (only g j p q y may use row 7). The card's names use it
     (demo_Wb13_1.adf), so legibility is judged at boot 4.
