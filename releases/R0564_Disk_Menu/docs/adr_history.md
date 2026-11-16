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
