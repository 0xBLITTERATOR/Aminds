R0574 - GATE 1 RECORD (specification) - 2026-11-26
===================================================

Model in force: Sonnet 5.5 (claude-sonnet-5-5), the Gate 0 decision (R0574_USB_Mouse_Joystick.md "Model"; docs/gate0_research.md 5.5): Sonnet for Gates 0-5. No deviation. No subagent ran. The session read no source
outside the repository and the pinned text layers (ref-notes-usb/spectxt: HID 1.11, HUT 1.7; r0566-sources: USB 2.0); no Circle, Linux or U-Boot; no WinUAE or vAmiga. Nothing was built, run or verified; nothing on
the board. The only program run was a throwaway script that reads am_pad_quirk.c's table and walks its short items (length 123, sum 0x1cb7, the input offsets of MJ-7.8): it is not in the repository and proves nothing
beyond the hand decode. Worktree /home/francesco/aminds-build/r0574-gate0-wt, branch r0574-gate0 (pulled: up to date at 1e1ff5e0 when this Gate 1 began). R0573 read from origin/r0573-gate0, head
85b390783b7120e3924d7a1cce171992d0514c18 (spec revision 5, ADR-0093 draft 5, ADR-0090 A3 draft 5, ADR-0086 A4 draft 4, gate2/review_1-3).

1. WHAT WAS WRITTEN (all under releases/R0574_USB_Mouse_Joystick/)
   specs/usb_mouse_joystick.md     the specification, revision 1: 20 sections; 108 numbered statements MJ-n.m, each graded [PRIMARY]/[AHRM]/[REPO]/[OBS]/[INF]/[CONV]/[INHERITED] with its source or its reason;
                                     IP1-IP9 (the reader's identities), AT-1..AT-9, HP1-HP10, FP1-FP32 (every foreseen failure with its PC injection and signature, or declared not separable), the verdict table, the register,
                                     Gate 3's order and readings, the inherited conventions named, open points O1-O6. The coordinator renames .txt to .md.
   docs/adr_0090_a4_draft.txt        ADR-0090 Amendment A4: rule 2's NAMED DEVICE (his D1 a, the paragraph quoted whole) and the K range's second tenant as additions to lists (K1-K9, MK mutants), the log's appended
                                     records, the Amends table, conventions, register.
   docs/adr_0093_a1_draft.txt        ADR-0093 Amendment A1: the wire's second and third tenants (one ring, one packetizer, one SEQ stream, one stage, one publisher), the arm test per kind and the room tests that spend no
                                     SEQ value, the shared publisher's one change, the duties on the wire (mouse: both; pad: none), hot-plug and DEAD, core 0's table, reporting and identities, determinism, the option; the words W8
                                     (ADR-0034 A2.4's row) and W9 (the packet contract's section 3).
   docs/gate1/domande.md            ONE question for Francesco, E1 (Italian, a/b, one Recommended, the reason). It has NOT been through the question check (his rule of 2026-11-25): that is the coordinator's step.
   docs/gate1/sitting_plan.md       the sitting S3b's sheet (Italian, his table form: kernel, log name, outcome), with the verdict table written before the sitting and the failure modes declared not separable.
   docs/gate1_record.md             this file.
   R0574_USB_Mouse_Joystick.md       its Gate 1 section and status updated.
   Not written (by design): a third ADR (ADR-0094 weighed and rejected, ADR-0093 A1 Form); any code, test or build file. Nothing in src/, tests/ or CMakeLists.txt was touched.
   Every ADR draft's header states that it is drafted against R0573's unmerged ratified texts at origin/r0573-gate0's head 85b39078.

2. THE DECISIONS (each is the session's under "ok avvia automaticamente e non chiedermi conferma", marked [CONV] in the texts with its reason; he ratifies or changes them with the ADR texts)
   (i)    ONE WIRE, THREE TENANTS: no new wire cell; the mouse and the pad write R0573's ring through its packetizer, stage and publisher (A1.1; MJ-4.1, MJ-8). A separate ring would need a merge on core 0 and an
          ordering rule the bridge does not have.
   (ii)   THE K RANGE: A LIST CHANGE (A4.2; MJ-5). K1-K9 and X1-X3 keep their meaning; each list grows: sixteen entry points, three more objects (usb_ptr.o, am_mouse_report.o, am_pad_report.o), K2's budgets
          (feed 3, floor 1), K3's five addresses, K4's list, K8's table. No new exception: the 123-byte table stays core 0's and the 48-byte map crosses by a cell (R0573's method for the keymap).
          THE ESCALATION TRIGGER NAMED AT GATE 0 WAS NOT HIT: no third range, no K rule's meaning changed. The test applied: the three units were read in full (MJ-5.8) and each rule checked against them.
   (iii)  RULE 2'S NAMED DEVICE exactly as his D1 a (A4.1; MJ-7.2): the paragraph, where it sits in A2.1 rule 2, the single-source cell (ptt: vid, pid, magic, state, map), the HID record kind rd=named, the code
          change (one test in usbh_enum_e15_next), the price he accepted, the alternatives. THE LOG PRINTS for every other class 3/0/0 interface whose request was made: RDESC records of 16 bytes, at most 16 an
          interface (the first 256 bytes), the total length in each, and a sum identity with the existing HID LEN record (MJ-9).
   (iv)   THE WIRE FOR THE PAD (the question Gate 0 left): nothing periodic (MJ-7.14): DEV_STATUS at mount/unmount/refusal and SW_STATE on change, the RP2040's. A discrepancy is NAMED (see 3, NEW-5).
   (v)    THE MOUSE: SET_PROTOCOL(boot) sent (E18 for {3,1,2}), NO SET_IDLE (HID 7.2.4: the default for mice is infinity; Appendix G: Set Idle optional for a boot mouse); a STALL means "not driven" (as the
          keyboard's); floor and repeat from usbh_ptr_tick with `now` passed by the worker (the glue calls no clock), never from a completion.
   (vi)   ROOM TESTS THAT SPEND NO SEQ VALUE (A1.2 item 2; MJ-8.5): the mouse's and pad's reports are discarded un-fed, the timed duties deferred, when the ring lacks room: only an EDGE group (mount, unmount, DEAD)
          can still be dropped. This makes the drop a defect path by construction for the new tenants and removes the need for any unit resync after a mouse or pad drop.
   (vii)  THE SHARED PUBLISHER'S ONE CHANGE (A1.3; MJ-8.3): it returns the dropped count; the keyboard's entry points do the unit resync (NEW-3).
   (viii) THE REFUSED PAD: DEV_STATUS 0x06 once, not armed, no unmount frame (MJ-7.11); other 3/0/0 interfaces send NOTHING (MJ-7.12; NEW-4).
   (ix)   THE REPORTING: stat.pt[26], " pt:" and " pd:" tokens from the SAME snapshot (no new live word, so none of the live-vs-snapshot or captures-before-puts defects of R0573's reviews can arise), identities IP1-IP9.
   (x)    THE BOOTS: two (the candidate F + USB_HOST + USB_KBD + USB_PTR, and the same with AMINDS_CORE0_PROBE), one visit; boot 1's rule-L row a CRITERION; the Competition Pro COLD-PLUGGED.
   (xi)   WHAT WAS SETTLED BY HIS ANSWERS AND NOTHING ELSE: D1 a (the rule and the log); D2 a (one release, one sitting).

3. FINDINGS OF THIS GATE 1 (Gate 0's findings read again against the code; NEW = not in Gate 0)
   NEW-1 THE RECEIVER'S INTERFACES ARE A HAZARD FOR "OTHER JOYSTICKS AS TODAY, READ": the RP2040's walk accepts any class 3/0/0 interface whose descriptor has a hat or an X/Y pair and two buttons, whatever the
         collection's usage, and the Pi has ONE pad state. The receiver 3151:4011's if1 (177-byte descriptor) and if2 (20) are 3/0/0 non-boot interfaces whose content nobody has seen. If a descriptor-walking Pi
         accepted one before the Competition Pro enumerated, the real joystick would be the "second pad" and dead; if it were refused it would send DEV_STATUS 0x06, which the model reads as "switch device
         detached" (am_pointing_post clears sw). Hence his question E1 (a: only the named device; b: others too) and MJ-7.12's rule that a non-named interface sends NOTHING. The dump (MJ-9) is what resolves HP10.
   NEW-2 GATE 0's P14 WAS WRONG: it said a pad unplug sends "SW 0 frame then DEV_STATUS 0x02". The RP2040 sets g_pad_sw = 0 and sends only DEV_STATUS (main.c:371-374; cpro_close :246-257) and the model clears the
         switch word on a detach (am_pointing_model.c:323-326). MJ-7.10 states the code's behaviour; the sitting's FP19 is built on it.
   NEW-3 THE SHARED PUBLISHER WOULD RESET THE KEYBOARD'S UNIT: R0573's KB-6.6 has the publisher call am_hid_report_init(&rep) on a drop (the keyboard unit's resync). With a second and third tenant publishing
         through it, a dropped mouse or pad edge group would make the next keyboard report MAKE every key held. The fix is behaviour-preserving for the keyboard and under the macro (A1.3). This is the one place where
         P5 touches R0573's keyboard text and it is listed by name (MJ-18.2).
   NEW-4 A NON-NAMED 3/0/0 INTERFACE MUST NOT SEND DEV_STATUS 0x06 (NEW-1's consequence): the RP2040's pad_dev_unsupported would clear the real pad's switch state through the model; MJ-7.11/7.12 restrict 0x06 to the
         one refused NAMED device; FP22's mutant (0x06 for a non-named interface) is killed by a held-direction test.
   NEW-5 A1.2 (13) AND (16) SAY "WHILE A DEVICE IS ATTACHED" (docs/adr/0034-*.md:839-840, :860-861); A2.2 (3) AND THE RP2040's CODE SAY "POINTING". The pad's "today" was read with the code. P5 follows the code and
         names the discrepancy (MJ-7.14, A1.4 item 3): an arguable point for Gate 2 and for his ratification, with its cost (625 more bytes a second) if read literally.
   NEW-6 THE ROOM TEST BEFORE THE UNIT, NOT AFTER (MJ-8.5): R0573's design drops a whole group when it does not fit and spends the SEQ values anyway (a gap, a release-all). For a mouse and a pad every report is
         restated (by the device or the floor), so testing the room BEFORE calling a unit makes the drop impossible for them; the keyboard's rule is unchanged (its groups carry edges nothing restates).
   NEW-7 CITATION CORRECTED: Gate 0 cited "HID Appendix G, PDF p.78". Appendix G is printed p.78 = PDF p.88 (the text layer: "=====PAGE 88=====" opens "78 Device Class Definition ... Appendix G: HID Request
         Support Requirements"; the table gives Boot Mouse Get Protocol and Set Protocol Required, Set Idle Optional). PDF p.78 is Appendix E. The claim stands, the page was wrong; MJ-6.1 cites it with both numbers.
         All other HID, HUT and USB 2.0 pages cited in the spec were re-read at this Gate 1 ([re-read]): 7.2.4 (PDF p.63), 7.2.6 (p.64), B.2 (p.71), F.5 (p.85), the null state (p.41), 8.1 (p.65), the glossary
         (p.91), HUT 4.2 (p.39), 4.3 (p.40), USB 2.0 5.7.3 (lines 2946-2949).
   NEW-8 HID 7.2.4 (PDF p.63): "The recommended default idle rate ... is 500 milliseconds for keyboards ... and infinity for joysticks and mice" and Appendix G "Set Idle: Optional" for a Boot Mouse: so the mouse gets
         NO SET_IDLE (the keyboard's E17 stays for {3,1,1} only). Gate 0 had not decided it.
   NEW-9 THE UNITS' STATIC STORAGE, READ: am_mouse_report.c and am_pad_report.c hold no static or global object, no table and no string; am_pad_report.c's switch (eight cases) is the one thing a compiler could turn
         into a table or a jump table (K5's two flags prevent it; the K4 size-0 check proves it at Gate 3); the 123-byte table is in am_pad_quirk.c, core 0's, and the walk (am_hid_descriptor.c: loops, two switch
         statements) is core 0's too, run ONCE at init. Gate 0 had said the table "must stay core-0-built" (U4/K4): this is how, by a cell.
   NEW-10 THE CPro's REPORT DECODE IS NOW HAND-DERIVED AND SCRIPT-CHECKED: 15 buttons at 0-14, a constant bit, a 4-bit hat at 16, 4 constant bits, X/Y/Z/Rz at 24/32/40/48 (0..255), two simulation bytes at 56/64,
         72 bits = 9 bytes, no Report ID; the vectors of MJ-7.8 (quarter-travel edges 63/64 and 191/192 included) are typed in the test, not computed from the unit.

4. WHAT R0573'S REVIEWS FOUND, AND WHERE THIS TEXT ANSWERS EACH (so that no defect of that family is repeated)
   B1 (rules the unedited units fail)  MJ-5.8: the three units read in full, no rule asserted of code not read; the exposure (a struct clear turned into memset) is a named Gate 3 reading, resolved by a flag or a
                                        ratified clause, never an edit (MJ-18.3 (a)).
   calls by name into tables           the new units call nothing of am_hid_descriptor or am_pad_quirk (am_pad_report.c includes the descriptor HEADER for the type only); K1 names both as refused targets; the cell
                                        carries the map instead (MJ-5.6, MK1e, MK1f).
   C1 (addresses formed in report paths) K3: usbh_ptr_cb_mout formed once, in init, stored, loaded (MJ-5.5, MK3d).
   C2 (tail-call br)                    K2 counts br xN as well as blr; -fno-optimize-sibling-calls is in K5 for the three new objects; feed's and floor's last calls are in tail position in the source (MJ-5.4).
   C3 (K8's nested chain)               the graph's new nodes and literal targets are written out (MJ-5.7), acyclic, the callback calls only am_packetizer_send.
   C4-class (a reader FAIL on a healthy run) IP8's margins are derived with the snapshot age (MJ-12.4); the information rows (lost, defer, hold) are never FAILs (MJ-16.3); the reader's false-FAIL guards are in T-READER.
   C5/N2/M1 (live vs snapshot; captures before uart0_puts) every P5 token comes from the one snapshot; NO new live word; no main.c edit expected (MJ-12.3); Gate 3 reads it (MJ-18.3 (c)).
   M2 (the DEAD order)                  usbh_kbd_dead, then usbh_ptr_dead, BOTH before usbh_publish (MJ-8.8); T-PTR's DEAD case.
   citations that do not carry          every HID/HUT/USB 2.0 page re-read (NEW-7); every code line re-counted at c9c4d50d (the E15 test at usb_enum.c:909, the three call sites of feed at am_mouse_report.c:109/121/124,
                                        the model's detach at am_pointing_model.c:304-327, A1.2 (13)/(16) at :839-840/:860-861, the pad driver at main.c:215/246-257); where a Gate 0 line number or page was off it is corrected (NEW-7).
   inherited conventions                MJ-19 names each (the hat origin, the CPI, C-PAD2, C-PAD1, the port pair, the button names, the new numeric conventions).

5. THE ESCALATION STATEMENT (CONCURRENT_RELEASE_PROTOCOL rules 10-14; Gate 0's named triggers)
   - A Gate 2 finding that P5 needs a THIRD worker range or changes a K rule's meaning: NOT HIT at Gate 1 (MJ-5.1, A4.2).
   - An unexplained rule-L, structure-check or hot-loop finding: none arises at Gate 1 (P5 adds no per-line core 0 code, MJ-11.2); it is Gate 3's reading.
   - An identity question needing a new descriptor mechanism: NOT HIT: the named device uses a cell and a magic, the pattern of kbt; no new mechanism (A4.1).
   The arguable point is stated in the texts: "the K range's second tenant is a change of the list" (MJ-20.3 (i)); if the blind Gate 2 reads it as a change of contract the release returns to Gate 1 with that finding
   alone, to the escalation agent its kind names. Sonnet 5.5 stays the model for Gate 2 (a fresh Sonnet reviewer).

6. COUNTS
   Numbered statements MJ-n.m: 108. K deltas: K1-K9 (A4.2), 13 new self-test mutants (MK1e..MK8d). Reader identities: IP1, IP1b, IP1c, IP4, IP6, IP7, IP7b, IP8, IP9 (R0573's I2, I3, I5 unchanged). Acceptance: AT-1..AT-9.
   Hypotheses: HP1-HP10. Failure modes: FP1-FP32 (32; NOT SEPARABLE in advance and declared: FP5, FP6, FP9, FP18, FP28, FP29; the other 26 injected on the PC before an image is delivered). Mutant families listed in MJ-13.2: 27 (variants counted within each), plus the 13 K-rule self-test mutants.
   Tests: T-PTT, T-PADREP, T-MOUSE, T-PTR, T-WIRE-P, T-CELLS-P, T-ID, T-K-ELF, T-K-NAMES, T-DRAIN, T-STRUCT, T-READER (12). Register rows: 12 listed (6 new: R-USB-PTR-CPI, R-USB-HATORIGIN, R-USB-CPRO-CAUSE, R-USB-PTR-MULTI, R-USB-PTR-DROP, R-USB-PADS-OTHER; 6 closed, carried or untouched).

7. OPEN POINTS
   O1  His question E1 (domande.txt): the text is written under a; b's changes are listed (MJ-20.2). The question has not been through the question check: the coordinator's step.
   O2  The blind Gate 2 attempt 1, on a fresh Sonnet, given the three texts and not this record's reasoning; then his ratification of ADR-0090 A4, ADR-0093 A1 and the specification's choices, BEFORE ANY CODE.
   O3  The arguable points for Gate 2 and for him (MJ-20.3): (i) list vs contract; (ii) the floor and the repeat on an in-memory wire; (iii) the named device in a ratified rule (his D1 a); (iv) the shared
       publisher's return value; (v) the pad's carrying neither timed duty.
   O4  Gate 3 re-bases on R0573 AS FROZEN (MJ-18.1): this text cites KB-n.m at revision 5; R0573's Gate 3 and 4 may move a clause (its own re-base note). The letters A4 (ADR-0090) and A1 (ADR-0093) depend on R0573's
       merge order (R0572 -> R0573 -> R0574): a header note of each draft.
   O5  Gate 3's readings (MJ-18.3): the three objects' machine code (memset, jump tables, .rodata), K2's literal counts, K8's frames, sizeof(am_pad_map_t) (expected 48) and sizeof(usbh_state_t) % 128, the pipe record's
       room for pk, the signed 64-bit compare, the structure check's reading, the exact lines of E18's loop and E16's mount call after R0573's code, the err record's step 18 for a mouse.
   O6  The sitting: his choice at Gate 4 whether it joins R0573's visit. The diskettes (Workbench 1.3 and the joystick title) are read in place from /aminds/disks; names go into the sheet at Gate 3.
   O7  Documents to update after ratification (the coordinator's, not this Gate's): NATIVE_USB_INPUT_MILESTONE_STATE.md's P5 row (R0574, Gate 1 done), CLAUDE.md item 1's table, the Release Document's gate table.

8. FILES COMMITTED (see git log): the list of section 1. Commit made with explicit paths, one git add per path; pushed to origin/r0574-gate0.
