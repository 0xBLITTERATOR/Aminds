ADR-0086 (the Disk Menu) - revision history
============================================

Revision 1 (2026-11-16): PROPOSED; docs/adr/0086-disk-menu.md at bbda0c57
(copied from releases/R0564_Disk_Menu/docs/adr_0086_draft.txt, 7ace14e9).

Gate 2 attempt 1 (blind, Opus 5.5, effort high, tree r0564-gate0 at bbda0c57,
read only): BLOCKED (B1-B3), conditions C1-C17. The review, verbatim:
releases/R0564_Disk_Menu/docs/gate2_blind_review_1.txt.

Revision 2 (2026-11-17): PROPOSED; releases/R0564_Disk_Menu/docs/adr_0086_draft_rev2.txt
(the main session copies it over docs/adr/0086-disk-menu.md). Status line:
"PROPOSED, revision 2 ... Gate 2 attempt 1 ... BLOCKED ... Next: a blind
re-review of the changed parts". No change under src/, firmware/, reference/.

Every finding was checked against the code before its disposition; the
file:line given with each is the one opened for it at bbda0c57. "ADR" below
means revision 2.

----------------------------------------------------------------------
BLOCKING
----------------------------------------------------------------------

B1  The probe's criterion (Context 6).  APPLIED.
    Verified: revision 1's code skipped every keyboard BREAK
    ((e >> 16) == 1 && kind == AM_KBD_EV_BREAK; old_bridge_host_probe.c:52 at
    bbda0c57), wider than the stated "other than the gap's BREAKs".
    Fix: the comparison now skips only the gap's own recovery events, the BREAK
    of raw 0x20 (the one key the run holds across the HOST packet, released by
    release_all, am_input_bridge.c:65-75) and clear_pointing's BTN 0 / SW 0
    (:53-57); each phantom run is also classified by its first phantom's kind.
    Re-run (cc -O2 -Wall, nice -n 19, 43.8 s; build under
    /home/francesco/aminds-build/r0564-probe/): the reviewer's numbers are
    reproduced exactly - ARG 0x01: 2,304 phantoms (2,302 K-MAKE, 2 K-BREAK),
    0x02: 2,311 (2,302 K-BREAK, 9 PTR), 0x0B: 9 (first at SEQ 0x01, a BREAK of
    raw 0x01); all 15 of 0x01..0x0F give phantoms; 0x00 and 0x10..0xFF (241
    values) give 0 phantoms and 0 losses. The decision (MENU = 0x10, 0x00..0x0F
    never assigned) stands.
    Where: old_bridge_host_probe.c (header comment and criterion),
    old_bridge_host_probe_out.txt (regenerated); ADR Evidence bullet, Context 6
    (rewritten: numbers, the false "14 values" and "0x0B without a phantom"
    struck with a note), D1.2 (reason corrected, "0x00 kept unassigned"),
    Alternatives ("2,304 ... every code in 0x01..0x0F does"), T-OLD (the
    corrected criterion; the 15 codes asserted to phantom).
    The hand argument is recorded in Context 6 as the rule any later HOST code
    or new type must satisfy, generalised to an image with valid types 0x01..V:
    A not in 0x01..V, ((T ^ A) + 1) mod 256 not in 0x01..V, T != 0xA1 (a
    necessary condition for a phantom, the window's checksum being the other);
    for T = 0x0A, V = 0x09 it gives exactly 0x01..0x0F, which the probe
    confirms. The TYPE-position case (T = 0xA1) was added to the reviewer's
    three for completeness (resync, am_input_bridge.c:166-186, hunts any 0xA1
    after byte 0). D1.2 binds it; R-DM-OLDIMG is narrowed to it (an aligned
    stream; a misaligned one is today's bad-frame regime, not claimed).

B2  Context 11's citation of -33,025 us.  APPLIED.
    Verified: docs/research/t10_spooky_b/findings.md:15 describes the split;
    the number is at sitting_2026-11-15/reading.md:16, status_t10.txt:25,
    releases/R0559_Lazy_Audio/tests/target/sitting_2026-11-15_p1/reading.md:11.
    Where: Context 11 (the split cited to findings.md:15, the number to the
    three); the same drift in gate0_findings.txt item 3 (:267-268) is
    annotated in place (a dated note under the line), not rewritten; E-DM-CITE
    records it.

B3  What tells the menu which diskette is in the drive (D7).  APPLIED, by
    the smallest correct change of the two the reviewer offered: ks_disk_swap
    returns an outcome.
    Verified in the code: ks_disk_swap is static void (main.c:2780); its only
    restore of `current` is D6's (:2797); the eject refused returns at
    :2809-2813, the kept swap at :2828-2835, the failed load at :2837-2852,
    the refused arm at :2861-2864 - none restores `current`, which
    am_disk_select_take advanced at the take (am_disk_select.c:152-170);
    ks_swap_boundary sets it on a successful insert (:2903) and leaves the
    drive empty on a refused one (:2898-2902); the boot sets it (:2033) and a
    failed boot load leaves the drive empty with current 0 (:2020-2027).
    am_disk_io holds only the lend (am_disk_io.h:91; I1) and no name;
    am_disk_swap only the pending name (am_disk_swap.h:91-98).
    Decision: the source of truth is three driver-owned facts read at render
    time on core 0 - am_disk_swap's pending name, the catalogue's `current`
    (whose meaning is now fixed: the diskette in the drive, or the incoming
    one, or the entry whose load last failed), and a new main.c word
    g_df0_empty ([driver], written at four named places). ks_disk_swap's
    body, order, calls and prints are unchanged; its return type becomes an
    outcome (ARMED, REFUSED_PENDING, REFUSED_EJECT, REFUSED_KEPT, EMPTY_LOAD,
    EMPTY_ARM; REFUSED_HASH from ks_field's hash branch), and ks_field applies
    one rule: EJECT/KEPT/HASH restore `current` to `prev`; PENDING keeps D6's
    restore; ARMED and EMPTY_* keep the incoming (so the gesture still moves
    past an entry whose load failed, ADR-0071 D5's recovery, and a bad file
    cannot trap the cycle). "Unchanged" is amended accordingly in D7.1 and
    D9. Deriving from am_disk_io was rejected (it would name another unit's
    member from main.c or add an accessor to a unit outside scope, and has no
    name).
    The eject-refused row is added (D7.2, with the hash image's and the
    refused arm's); after EMPTY_*, Return on any entry, `current` included, is
    a swap (a retry), so D7.2's same-diskette rule no longer refuses it.
    The menu stays open on every refusal (status row, cursor on the entry
    asked for); only ARMED closes it (D7.2, D7.3; Question 14).
    Amends rows: 13a (ADR-0071 D5, 0071:38-46, "the next gesture recovers" ->
    "the next request"), 13b (ADR-0071 D11, 0071:72, the outcome), 14a
    (ADR-0071 :80, D8's window counting per taken request).
    New question: Question 15 (the restore applies to the gesture too - a
    behaviour change of the gesture; recommended (a), one truth, ADR-0071
    D6's own reason, 0071:48).
    Where: Scope, Context 14 (rewritten), Terms, D3.1-D3.2, D7.1-D7.6, D9,
    Amends 13a/13b/14a/16, Alternatives (three entries), Consequences (the
    gesture), T-MENU, T-SWAP, Questions 1, 8, 14, 15.

----------------------------------------------------------------------
CONDITIONS
----------------------------------------------------------------------

C1  The port's new public symbols.  APPLIED.
    Verified: down is [host] (am_input_port.h:111); A1.D3 says kbd_input.c
    names no member of g_port (0068:876); the release at open, the Caps bit at
    close and the orphan count all read it.
    Fix: two public host-group functions (D2.4): the release of the held keys
    (but one code, ascending, through the push path, reporting which were
    released) and a read of one down bit; D2.6 and D2.10 use the read. Rows 9
    and 10 say two (seven public functions in all); row 8 says kbd_input.c
    still names no g_port member. Consequences: check_component_observation's
    port row (R4b group table) amended.

C2  sink_reset and the RESET order.  APPLIED.
    Verified: check (2) pins all three sinks (check_input_boundary.sh:117-129,
    sink_reset at :119); Roadmap v2.2:329.
    Fix: D2.1 names all three sinks; D2.7 makes the order the rule: close
    first (D2.6's pushes), then the RESET's push. Row 8 and the check (2)
    amendment cover the three. Question 3's text says "closes, then passes".

C3  A MAKE while closed clears `owned`.  APPLIED.
    Verified: filter_proto.c:138 (`if (k == AM_KBD_EV_MAKE) F.owned[c] = 0u;`).
    Fix: D2.3; T-FILTER gains a mutant for it.

C4  A detach while open clears that class's last-seen word.  APPLIED.
    Verified: the model clears btn on a pointing detach and sw on a switch
    detach (am_pointing_model.c:312-326; arg bit 1 selects the class).
    Fix: D2.5; T-FILTER covers it with a mutant.

C5  T-FILTER coverage.  APPLIED.
    Verified: the prototype never fills the 4,096-event queue (no refusal
    path driven) and draws no RESET, ATTACHED or DEV_STATUS detach while open
    (filter_proto.c's generators).
    Fix: D2.9 states the gap; Acceptance item 5 lists the full queue and
    refusals at open, close and while open, RESET while open, keyboard
    ATTACHED/DETACHED, DEV_STATUS attach/detach per class, and three new
    mutants.

C6  D8.2's identity claim.  APPLIED by narrowing the claim (the reviewer's
    second option), with the byte-identity kept as Question 10 (b).
    Verified: am_packet.h is shared verbatim with the firmware, and the
    contract says both codebases "must share exactly this header"
    (packet_contract_rp2040_pi.md:121); am_input_bridge_init has callers in
    kbd_input.c:102, main.c:4621, tests/machine/test_input_bridge.c (nine),
    firmware/rp2040/tests/test_rp2040_firmware.c:80; test_input_bridge builds
    src/hal/am_input_bridge.c with include/ (CMakeLists.txt:2963-2966).
    Fix: D8.2 lists what the option guards (board files only) and what is
    unconditional (header, bridge, port functions, D6, the outcome and drive
    word); an OFF image has no menu and is not byte-identical; the rollback is
    the shipped R0559 file. Which configuration the host tests and the
    firmware build use is stated. T-ID keeps the objdump obligation and says a
    difference returns to Gate 1; the OFF cmp is withdrawn unless Question 10
    is (b), whose text includes the contract §6 amendment.
    Question 10 rewritten: (a) narrowed claim (recommended), (b) every change
    under the option with cmp, (c) separate default-flip release.

C7  D4.5's "Denise's cost by construction".  APPLIED.
    Fix: D4.5 calls it an assumption (the panel buffer is not colour[] and can
    be colder); D4.6, Amends row 19 and Consequences say "under D4.5's
    assumption"; R-DM-COST names it.

C8  The double buffer two versions stale.  APPLIED.
    Fix: D4.6 - a 16-bit stale-row mask per buffer; a render draws the back
    buffer's stale rows with the changed ones, then marks those stale in the
    other; the swap only when a render happened. Cost (computed from
    panel_cost_out.txt's figures): the open, one whole panel (170-187 us x1,
    340-375 us x2); the first change after the open, the other whole panel
    once (same bound); a later cursor move at most four text rows, 44-92 us.
    Alternatives: the stale-mask-less render rejected; both-buffers-at-open
    considered (680-750 us at x2).

C9  The latch, the bodies, short lines, single buffer.  APPLIED.
    Verified: ks_cut's gate `if (!lace || lof)` and its comment ("one acquire
    load of `back`, no clean, no mailbox, no UART, no wait, no write to any
    machine object", main.c:2081-2087, 2089-2100); gov_present_gated's same
    gate (main.c:1419-1462); ADR-0084 D14.3 (0084:309); the woven and doubled
    bodies (am_fb_rpi4.c:1007-1019, :1020-1037); n clamped per line
    (:957-972); single buffer draws the shown buffer (:977-985).
    Fix: D4.1 (a panel variant of each of the two bodies - two new bodies; the
    panel span over [px0, px1) whatever n; the black fills spelled), D4.3 (the
    latch in ks_cut inside its gate after fc0_cut, or in gov_present_gated
    inside the same gate; two core-0 stores; ks_cut's comment gains a clause;
    ADR-0084 D14.3 annotated, Amends row 23a; single-buffered images can show
    half a panel for one field, R-DM-SINGLEBUF), T-PANEL limited to images
    with a flip and extended to short lines and the stale mask.

C10 10 list rows, 26 pages.  APPLIED.
    Fix: D3.3 enumerates the 16 rows (title, drive, separator, 10 list,
    separator, status, help); D6.1 (c) "10 ... 26 pages"; T-MENU and
    Question 6 updated.

C11 The firmware's main.c.  APPLIED (the claim dropped).
    Verified: main.c:387 passes hid_key_edge (main.c:280-284, which calls
    am_kbd_mcu_key); main.c is not host-tested (main.c:2-5).
    Fix: D1.1 and Scope - main.c gains one wiring, a host-edge callback that
    calls am_kbd_mcu_host, passed at the feed call or the report's init (Gate
    1's choice); every rule stays in the host-tested modules.

C12 "HID boot reports do not repeat".  APPLIED.
    Verified: a press is emitted only for a usage absent from the previous
    report (am_hid_report.c:163-169), so a repeated report emits nothing at
    any idle rate. No source for "do not repeat" was found; the claim is
    replaced.
    Fix: Context 2, D1.3; T-FW asserts a repeated identical report gives no
    HOST packet.

C13 Contract §4's unknown-type outcome.  APPLIED (amended in the contract).
    Verified: §4 has rows for bad CHK/FRAME_VER, unknown version and SEQ gap,
    none for an unknown type (packet_contract_rp2040_pi.md:72-81).
    Fix: D1.7 adds the §4 row (bad frame, resync, gap at the next packet,
    release-all; D1.2's rule for a new type's ARG; reserved HOST codes ignored
    and counted); Amends row 6a. Reason given: the rule binds both codebases,
    so it belongs in the document they share.

C14 The checks broken or still to satisfy.  APPLIED.
    Verified: check_pointing_integration.sh (4) at :122 (pattern
    `am_input_bridge_init(&g_bridge,sink_event,sink_reset,sink_pointing,`,
    reason at :125); check_audio_lazy_structure.sh (d)'s closed memset/memcpy
    list (:290-304); check_board_hash.sh (12) (:333-362); A3.D10's replica
    sinks (0058:1221; R0550's test_presented_area.c:33);
    check_component_observation.sh row (13) (:53-59, :75-76).
    Fix: Consequences lists each (amended, or still holds and re-run); D1.4
    keeps the fourth sink at construction (check (4)'s reason); D4.1 says the
    replicas do not get the panel; Amends row 20 annotated.

C15 The font rules and the provenance limit.  APPLIED, with the optional
    shift-tolerant comparison adopted.
    Fix: D5.3 (2) - column 7 the gutter of every glyph, rows 0-6 the body,
    row 7 the descender row (the gutter for every glyph without a descender);
    the descender-capital contact stated. D5.3 (3) - the statement certifies
    what was opened, not the drafting model's recall; Context 12 notes it;
    R-DM-FONTCMP carries the limit. D5.3 (4) - per glyph the least distance
    over shifts of one column and one row each way. Acceptance item 12.

C16 "About 15 diskettes"; the print's UART time; take's rule vs reason.
    APPLIED.
    Verified: "about 15 diskettes" appears only in gate0_findings.txt:367-368
    with no source (grep of the Gate 0 record and both research records).
    Fix: D6.1 (d) drops the number; D6.1 (b) and D6.4 state the sorted
    print's UART time, computed: about 90 B a line at 11,520 B/s, 2.0 s at
    256 entries, 0.08 s at his card's 10; Consequences and Question 5 carry
    it. D7.2 and Question 8 now cite the rule ("fewer than two entries",
    am_disk_select.c:164) and its reason ("a cost for no change", :159-162)
    separately.

C17 The sitting.  APPLIED.
    Verified: R-0070-MOUSE OPEN (SIMD_PATHS_MILESTONE_STATE.md:170); ADR-0070
    D7 (0070:157), the mouse's [BI] rate (:115), a dropped [BI] line damages
    the capture (:125). No source in the tree for opening the Workbench 1.3
    Shell without the pointer was found.
    Fix: Context 18 (new); the board table gains a "failure decides" column
    (boots 2, 4, 5 each decide something); boot 0's failure rule (flash the
    unmodified f65bab8c... rebuild to separate toolchain from change; tied to
    R-DM-FWHASH's trigger); boot 1 includes Return on a diskette to show the
    hash image's refusal; boot 4 names his approval of the glyphs; boots 1 and
    3 are merged as row 1 under Question 17 (a), with "the first 3,000 fields
    never opened" checkable from the filter's printed field of its first open,
    and the split restored if Question 17 is (b). D8.3 and Question 9 now say
    boot 1.
    New questions: Question 16 (the Shell without the mouse: (a) Intuition's
    keyboard pointer control, its keys to be cited from the RKRM at Gate 3 -
    the session's recollection is marked as such and nothing rests on it;
    (b) no Shell, the comparison carrying the proof; (c) the mouse, repeat if
    damaged) and Question 17 (boots 1 and 3 merged, recommended (a), the menu
    used before three minutes because of R-UART-RX-DAMAGE,
    releases/R0543_Cores_Default_Flip/docs/gate0_research.md:182).

----------------------------------------------------------------------
Review header items (not numbered findings)
----------------------------------------------------------------------

- "Amends table incomplete": ADR-0071 D5 -> row 13a; ADR-0071 :80 D8 window
  counting -> row 14a; contract §4 -> row 6a; ADR-0084 D14.3 -> row 23a. Also
  added: 13b (ADR-0071 D11). Rows 8, 9, 10, 20 changed.
- "Listed rows classified correctly": no change to the others.
- Contested: none. Every finding was confirmed against the code or the
  documents cited above and applied.

New questions for Francesco created by revision 2: 14 (the menu stays open on
a refusal), 15 (the gesture's position restored after a refusal), 16 (boot 1's
Shell without the mouse), 17 (boots 1 and 3 merged). Changed: 1 (the ADR's
own points), 3 (the order: close, then pass), 10 (what OFF promises).

======================================================================
Revision 2 -> 3
======================================================================

Gate 2 attempt 2 (blind, Opus 5.5, "effort not observable", tree r0564-gate0
at a2b1e900, read only, adr_history not read): PASS WITH CONDITIONS, R2-1..
R2-10; before ratification R2-1, R2-2, R2-3, R2-4, R2-7(b); "No redesign".
The review, verbatim: releases/R0564_Disk_Menu/docs/gate2_blind_review_2.txt.

Revision 3 (2026-11-17): PROPOSED; releases/R0564_Disk_Menu/docs/
adr_0086_draft_rev3.txt (452 lines; drafted on Opus 5.5, configured effort
high, ~/.claude/settings.json modelSettings). Status line: "PROPOSED,
revision 3 ... Gate 2 attempt 2 ... PASS WITH CONDITIONS ... all ten
conditions are applied in revision 3 ... Awaiting Francesco's
ratification" (rev3:3). No change under src/, firmware/, reference/ (git
diff of src firmware include reference tests tools third_party between
bbda0c57 and a2b1e900 is empty, and revision 3 touches none of them).

All ten conditions are applied in the ADR; NONE is left to Gate 1. Each was
checked against the code before its disposition; code file:line is as
opened at a2b1e900; "rev3:N" is the line of adr_0086_draft_rev3.txt.

R2-1  The drive holding a diskette not in the catalogue.  APPLIED
      (required before ratification).
      Verified: main.c:2033 discards am_disk_select_set_current's result;
      same() is byte-exact (am_disk_select.c:19-32); FatFs cmp_lfn compares
      ff_wtoupper of both sides (third_party/fatfs/ff.c:1921); current is 0
      after init (am_disk_select.c:46, init called at main.c:2017); the
      add refuses past the bound (:56) and at 64+ characters (:65-68);
      ks_catalog_entry also skips non-.adf names and ._ forks
      (main.c:1857-1873), a fourth case the review did not list; the default
      power-on name is Wb13_1.adf (src/hal/rpi4/CMakeLists.txt:450-451,
      AM_KS_DISK_IMAGE at main.c:1679); a failed boot load returns before
      :2033 (main.c:2020-2027); a refused boot insert returns at
      main.c:2057-2062.
      Fix: the drive word becomes g_df0_drive with three values,
      CATALOGUED / FOREIGN / EMPTY; the boot keeps the lookup's result
      (FOREIGN when it fails); its writers listed (rev3:200-208); the
      invariant reworded (rev3:210); FOREIGN's drive row shows the power-on
      name (rev3:125), the cursor goes to the first entry (rev3:124), and
      Return on any entry swaps, SAME never applies (rev3:194, rev3:176);
      D6.4's sort placed between the walk (main.c:2018-2019) and the boot
      load (:2020), so before :2033 (rev3:171); Context 13 states the four
      cases (rev3:68); Context 14 corrected (rev3:70). The hash image:
      main.c:3024-3031 leaves the take's advance; REFUSED_HASH's restore is
      noted in D7.2 (rev3:196), Amends row 11 (rev3:252) and a new row 14b
      for ADR-0071:80's "The hash image refuses the gesture exactly as
      before" (rev3:259), Question 15 (rev3:429). No tool parses the print
      (grep of "disk change NOT taken" over *.c *.py *.sh *.pl: only
      main.c:2790, :3029, R0529's tests of the [R0529] form and R0564's
      citations.sh:41). T-CAT (rev3:340) and T-SWAP (rev3:349) extended.
      Case-insensitive lookup recorded as considered and not taken
      (rev3:210, Alternatives rev3:309).

R2-2  The menu's decode reads no drive fact of its own.  APPLIED (required
      before ratification).
      Verified: ADR-0071 D11 (0071:72) "no host-half function reads or
      writes them"; hal_wait_cb calls kbd_input_poll (main.c:399-403);
      kbd_input_poll's call sites main.c:2962 (ks_field), :2702 (ks_drain),
      :402; ks_field calls ks_disk_swap (main.c:3033), whose load is at
      :2837 - so the decode can run inside ks_field, between two of its
      statements that make a call, never concurrently (one core).
      Fix: (a) D3.4 (rev3:126-132): the menu unit calls no am_disk_swap_*,
      reads neither g_df0_drive nor any member of am_disk_select_t or
      am_disk_swap_t; it knows the drive only through the view ks_field
      writes. (b) D3.2 (rev3:124): every key but F12, Esc and RESET,
      Return included, is ignored until a view written after the open has
      been read. (c) D7.1 (rev3:176-180): SAME (and REFUSED_PENDING / the
      hash refusal) is decided by ks_field on live facts at first sight
      and again at the take, so a gesture latched before the open and taken
      in the same field (the gesture is taken first, main.c:3021-3036)
      cannot be decided on a stale snapshot; the menu never decides a swap.
      D7.2's table gains SAME (rev3:186) and the REFUSED_PENDING row's
      "the menu does not post while busy" is replaced (rev3:187). Context 9
      records the call sites (rev3:58). T-MENU names the case (rev3:339).

R2-3  The close on ARMED and its pushes.  APPLIED (required before
      ratification).
      Verified: A1.D3's kbd_input.c bullet (0068:876); A1.D1's R8 listing
      of every kbd_input_port() use (the review cites 0068:855; the text is
      on 0068:856); %GROUP_DRV (tests/check_component_observation.sh:661-
      666) and R3's object list (:923-924); check (2)
      (tests/check_input_boundary.sh:117-129); kbd_input_poll's body
      (kbd_input.c:169-176).
      Fix: ks_field writes only the outcome word; the close and its Caps /
      BTN / SW pushes run in the menu's host-group step called by
      kbd_input_poll after its drain (D2.1 rev3:110, D2.6 rev3:115, D3.4,
      D3.5). kbd_input.c's host functions: the four sinks (sink_host new)
      and kbd_input_poll; g_disk_menu a fourth file-scope object; a wiring
      accessor beside kbd_input_disk_select (kbd_input.c:193-204). R8's set
      UNCHANGED (main.c gains no kbd_input_port() use); the kbd_input.c row
      and check (2) amended where they live; Amends row 8 rewritten
      (rev3:248); Consequences (rev3:321-323); Alternatives (rev3:307).

R2-4  The render bound.  APPLIED (required before ratification).
      Verified: one text row 11-12 us (x1) / 21-23 us (x2), whole panel
      170-187 / 340-375 us (gate0/panel_cost_out.txt); one ks_field per
      field and one latch per presentation unit (1 field, 2 under LACE).
      Fix: D4.6 (rev3:148): with k renders of c changed rows between two
      latches, the next render draws up to k*c + c rows, never more than
      16; k <= 2 by construction; a cursor move inside a page: 4 rows,
      44-92 us (k = 1) or 6 rows, 66-138 us (k = 2); a page change and any
      render bounded by the whole panel, 170-375 us. Revision 2's figure
      was also silent on page changes, which touch the 10 list rows; now
      stated. Consequences (rev3:317); T-PANEL covers k = 1, 2 and up to 8
      and page changes (rev3:341).

R2-5  T-OLD's subject pinned.  APPLIED (not deferred).
      Verified and hashed at a2b1e900 in this session:
        src/hal/am_input_bridge.c        sha256 0a8c3ba263f6fbccaa380fd826a115c00136fe555661cf4dd64a1240506df139  blob dff4de9ab2ee55387fd5dbfe3e43f0b5e01b5a25
        include/aminds/am_input_bridge.h sha256 57b265f722932088e6543a8eddb2a1346e17a4c1a0da52982c7bd57eeddffc0c  blob b7f16d7f31b81ac833447b0795202226e283895c
        include/aminds/am_packet.h       sha256 56823cb3351370ef313f90ab7ee42796233db605ca5f3e0aa6e019b3fffc2367  blob e91f95d8b36c5f0a91302d7a75b121092a44db20
      (the probe builds from these, old_bridge_host_probe.c:14-17).
      Precedent: R0524's verbatim reference copy and its start-up hash
      check (releases/R0524_Input_Host_Halves/specs/input_halves.md:5,
      :314); ADR-0068 A1's T1 paragraph is 0068:889 (the review cites
      :888).
      Fix: T-OLD (rev3:335) runs against verbatim copies in R0564's
      tests/host/ref/, hashes recorded in the ADR; a differing copy fails
      the test's start-up. The copies themselves are made at Gate 3 from
      the blobs (they are test files; the ADR fixes their identity now).

R2-6  T-ID's operational definition.  APPLIED (not deferred).
      Verified: git diff --stat c25edc81 a2b1e900 over src include
      third_party CMakeLists.txt is empty (c25edc81 is R0559's freeze
      merge); the shipped recipe (F image, r0559-bench-f, Wb13_1.adf;
      releases/R0559_Lazy_Audio/docs/gate5_freeze.md:34); the toolchain
      ~/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin
      holds aarch64-none-elf-gcc and aarch64-none-elf-objdump.
      Fix: T-ID (rev3:343-348): the base build at a2b1e900 by the shipped
      recipe counts only if byte-identical to the shipped file (sha256
      a0c8f9dc...); objdump -d --no-show-raw-insn of fb_on_line; the two
      loops from head label to back-branch, mnemonics and operands;
      addresses removed, internal branch targets relative to the loop head,
      external targets and literals by symbol; registers NOT renamed; pass
      = equal loops and only the compare, branch, call and argument set-up
      added. The reviewer's suggestion adopted: the panel variants live in
      one separate noinline function behind the per-line branch (D4.1,
      rev3:140).

R2-7  (a) APPLIED: sha256 a0c8f9dcfecd45efef2f8897e772a7d813248c640c07b82bf42b71e52cb23907
      re-hashed in this session from
      /home/francesco/aminds-target-images/kernel8-r0559-shipped.img
      (941,788 B), equal to SHA256SUMS:1 and to gate5_freeze.md:34; the file
      is kept through the sitting (D8.2 rev3:217; Rollback rev3:362).
      (b) APPLIED (required before ratification), as a decision for
      Francesco: new Question 18 (rev3:440), recommended (a) save the
      flash before boot 0, (b) the unmodified rebuild, equivalence
      unproven. The tool is cited: picotool save, README.md:389-475 of the
      picotool source the SDK fetched for this build
      (/home/francesco/aminds-build/r0564-gate0-rp2040/_deps/picotool-src/,
      commit 6f6458d7), "-a, --all Save all of flash memory", "-v, --verify
      Verify the data was saved correctly". Found in this session: the
      picotool binary built there (v2.3.0) has no save command ("ERROR:
      Unknown command: save"), so Gate 3 provides one with USB and cites
      the exact command and the way back onto the device. D8.5 (rev3:220-
      223); boot 0's row (rev3:356) and its failure rule; the Rollback
      paragraph (rev3:362) now agrees with boot 0 (revision 2's "the image
      flashed now, not a rebuild" contradicted boot 0, which overwrites it);
      R-DM-FWHASH (rev3:369).
      (c) APPLIED: D8.2 (rev3:217) states the OFF gesture's two
      differences (sorted cycle; position restored after a refused eject,
      a kept swap or the hash refusal); Question 10 (a) (rev3:413).

R2-8  The inserting state and the bounded wait.  APPLIED (not deferred).
      Verified: fc0_cut returns 0 and counts cdrop when no buffer is free
      (src/hal/rpi4/smp_flip_cells.h:56-87, :85); fstall after
      AM_FC_STALL_FIELDS = 50 (smp_flip_ctx.h:52; main.c:1340-1352);
      ADR-0084's longest legitimate gap "at most 4 fields" (0084:263);
      core 0's publication count is fc0_t's head (smp_flip_cells.h:49),
      printed as fp (main.c:2216), "publications core 0 stored" (0084:187);
      AM_KS_FIELD_US 19967 (main.c:1709); the swap is taken after /KBRST
      in the same field (main.c:3014-3020).
      Fix: D3.5 (rev3:133-137): every key but RESET ignored while
      inserting, before and after the take (a posted request is never
      withdrawn; its eject may have run); RESET closes the menu (D2.7) and
      the request stays posted, its outcome consumed while closed; the
      state bounded, about 0.96 s. D7.3 (rev3:197): "published" defined on
      core 0's words only (head advanced by 2 since the latch with the
      row, or the next latch point without the flip core), may be a field
      late, never early; the take is made at the latest at the 6th field
      boundary (4 + one unit of at most 2 fields), counted dm_take_late.
      D4.3's latch and Amends row 23a note the one extra load and store.
      Context 10 (rev3:60), R-DM-STOPFRAME (rev3:373), Question 7
      (rev3:404), Alternatives (rev3:308).

R2-9  Owners for the menu unit.  APPLIED (not deferred), by the owner-tag
      form, without a named exemption.
      Verified: am_disk_select's pending set at am_disk_select.c:146 and
      cleared at :157, and am_disk_select has no row in
      check_component_observation.sh (grep: no disk_select row; only the
      accessor in %GROUP_DRV:665 and R10's take pattern :2035-2045);
      am_disk_swap's row is the model (:2397-2434).
      Fix: D3.4 (rev3:126-132): the request is (seq, index + 1), written
      by the host group only; ks_field keeps taken ([driver]); the outcome
      (seq, outcome) is [driver], the menu keeps seen ([host]); the view
      is [driver]. No word has two writing groups. Cross-group reads only
      of the hand-off words. A new check row (R1, R2, R3, R4 with tags,
      R6, R7); kbd_input.c's row and row (13) amended; Amends row 10a
      (rev3:251); Alternatives (rev3:306).

R2-10 (a) APPLIED: D2.4 (rev3:113): out_codes lists every code for which
      a BREAK was attempted, refused included (filter_proto.c:99-100 marks
      owned whatever the push returned).
      (b) APPLIED: D2.3 (rev3:112): ATTACHED clears owned in every state
      (filter_proto.c:124-128: STATUS handled before the open test).
      (c) APPLIED, as a decision for Francesco: Context 19 now quotes the
      Roadmap verbatim (Aminds_Strategic_Roadmap_v2.2.md:337, "it is hidden
      unless F12 is pressed and shows nothing of the emulator but the
      catalogue") and names revision 2's paraphrase (rev3:80); D3.3 states
      the title (naming the drive, no product name, version or counter),
      status and help rows and refers to Question 1 (rev3:125); Question 1
      gains the reading, (a) confirm (recommended), (b) no status and no
      help row (rev3:385-388).
      (d) APPLIED: E-DM-CITE CLOSED. Verified in this session: git
      merge-base --is-ancestor a531b172 a2b1e900 succeeds; 53c6b6c8's
      parents are 7ace14e9 and a531b172. Context 8 (rev3:56), the register
      row (rev3:377), the Amends "-" row (rev3:276).
      (e) APPLIED: the Status line (rev3:3) no longer says "This file is
      the draft; the main session copies it over"; it names the draft file
      and says docs/adr/0086-disk-menu.md holds it once copied.
      (f) APPLIED: Context 2 (rev3:42) and D1.3 (rev3:92): a press is also
      emitted for every usage of the first report after am_hid_report_init
      (!r->have_previous, am_hid_report.c:165 - the review cites :164,
      the for loop's line; have_previous cleared at :28), which runs at
      power-on, mount and unmount (firmware/rp2040/src/main.c:497, :310,
      :353): F12 held at a plug-in sends one MENU.

----------------------------------------------------------------------
Found while applying (not a numbered condition)
----------------------------------------------------------------------
- Boot 1's row said "If Question 17 is answered (a), this row is two
  boots", against Question 17's own options ((a) one boot, (b) two);
  corrected to (b) with a note (rev3:357).
- Two review citations are one line off and are cited at their actual
  lines: 0068:855 -> :856 (R8's paragraph), 0068:888 -> :889 (T1's), and
  am_hid_report.c:164 -> :165. None changes a finding.

Questions for Francesco after revision 3: 1 (changed: the rev-3 points and
the Roadmap reading of R2-10 (c)), 7 (changed: the bounded wait and the keys
while inserting), 10 (changed: the OFF gesture), 15 (changed: the hash
image), 18 (new: the firmware rollback, R2-7 (b)). The others stand.

## Ratification (2026-11-17)

Francesco, as received: *"R0564: ratifico; tutte a»."* Every one of Questions 1-18 is answered (a) (the list is in ADR-0086, *Questions for Francesco*). Revision 3 is the ratified text. The Amends notes were applied in the ratification commit: ADR-0034, `packet_contract_rp2040_pi.md`, ADR-0058, ADR-0059, ADR-0068, ADR-0070, ADR-0071, ADR-0081, ADR-0084. The rows marked "unchanged" or "not applicable" (5, 12, 15, 21, 23, 24, 26, 27, 28) carry no note. Row 16 (R0479's selection unit, not an ADR) is superseded in the file's own comments at Gate 3. Row 29 (R-0070-SWAP) is re-homed by Question 12 (a).
