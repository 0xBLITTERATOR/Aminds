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


=====================================================================================================================================================================================================
REDRAFT AFTER GATE 2 ATTEMPT 1 (2026-11-26)
=====================================================================================================================================================================================================

Model in force: Sonnet 5.5 (claude-sonnet-5-5), the Gate 0 decision; no deviation; no subagent. Worktree /home/francesco/aminds-build/r0574-gate0-wt, branch r0574-gate0 (pulled: up to date at d2ec0741 when this began); the project
directory /home/francesco/projects/Aminds was not touched. Texts only: no code, build, test or board. R0573 re-read from origin/r0573-gate0, head 85b390783b7120e3924d7a1cce171992d0514c18 (unchanged since Gate 1).
Inputs: docs/gate2/review_1.txt (verdict PASS WITH CHANGES: C1-C6, N1-N11, his decisions D-1..D-9), docs/gate1/risposte.md (his E1 a, binding, with the price), docs/gate1/question_check_gate1.txt.
Versions: specs/usb_mouse_joystick.md revision 2, docs/adr_0090_a4_draft.txt draft 2, docs/adr_0093_a1_draft.txt draft 2. Each finding was verified against the code or the text it cites BEFORE it was applied; none was rejected.

DISPOSITION, FINDING BY FINDING
  C1 (a discarded mouse report's buttons)  VERIFIED, APPLIED. Code: am_mouse_report_floor emits r->buttons, the unit's PREVIOUS word (src/hal/usbhid/am_mouse_report.c:132-139), and am_mouse_report_feed is the only writer of
       r->buttons (:105-110); a report not fed never reaches it, and with idle infinity (MJ-6.2) a boot mouse reports on a change only. So revision 1's sentence "its button word is restated by the floor within 8 ms" was FALSE
       and is WITHDRAWN by name in MJ-8.5 (and A1.2 item 2). Adopted the reviewer's (a): a pending slot, MJ-8.10 (new). Design in a few lines: ONE slot in usbh_state (pend[8], pend_len; 9 bytes) holding ONE whole mouse report
       that failed the room test; the arm test and the room test share the number 15, so a park always opens a hold episode and the pipe is unarmed while the slot is occupied (the device keeps its newest report, so nothing
       can overtake it); usbh_ptr_hold_poll feeds the parked report FIRST when 15 bytes are free, then arms held pipes; the slot is emptied unfed at unmount, disarm, rule 1 and DEAD (no ghost press after DEV_STATUS 0x00).
       Counters pt_park, pt_unpark, pt_pdrop (stat.pt[26] becomes pt[29], 116 of the 208 bytes); identities IP10 (occupancy 0 or 1, snapshot) and IP10b (nothing parked at rest, cross, D >= 4); pt_lost now counts only the
       impossible case (a report finding the slot occupied) and is a FAIL, IP4 gains it. Failure modes and injection: FP10 reworded (the ring-full case includes a button RELEASE parked and fed after the fake core 0
       resumes, the model's button word read at the end), new FP33 (a parked report fed after the unmount: ghost press) and FP34 (never fed, fed twice, late or overtaken); mutants added in MJ-13.2. The pad keeps the
       discard, with the reviewer's qualification written in: the restatement holds for the named device only (122 reports a second), the only pad driven. CONSEQUENCES OF THE ADDITION, all list changes and named: usbh_ptr_hold_poll
       now stages frames, so it joins the entry points that publish and run the stage guard (MJ-8.4), the callers of usbh_dead (K1, MJ-5.3, A4.2), the loaders of the callback (K3) and the K8 graph (new mutant MK8e: fourteen K9
       mutants). NOTE FOR THE COORDINATOR: the brief's words were "a held latest button state re-published when room returns"; the reviewer's recommended (a), which I took, parks the WHOLE report (button word and displacement)
       and feeds it whole, which re-publishes the latest button word through the unit's own edge detection and loses no displacement; holding only a button state would still lose the displacement and need a second path.
  C2 (the publisher's whole change)  VERIFIED against R0573 KB-6.5/6.6 (specs/usb_keyboard.md rev 5 lines 282-296: kb_fr += stage_fr, kb_drop += stage_fr and am_hid_report_init on a drop inside the publisher; KB-6.5's guard
       resets the stage together with am_hid_report_init; usbh_kbd_free does not exist in R0573's text, so it is new). APPLIED: MJ-8.3 rewritten as seven numbered parts and A1.3 likewise: usbh_pub_t {published, dropped}
       returned by usbh_kbd_publish (extern, noinline, kb_wr stays inside it); the keyboard's four entry points do kb_fr/kb_drop/am_hid_report_init from the return; new externs usbh_kbd_free and usbh_kbd_stage_guard (the
       latter resets the stage WITHOUT the keyboard's unit and serves usb_ptr.o only, so R0573's own KB-6.5 guard is NOT edited); the three are in the K range and not entry points (MJ-5.2, A4.2, the A3.1 sentence "defines
       extern functions all named usbh_kbd_*; EIGHT of them are entry points" already admits them); KB-12.5 finds the publisher as a global symbol, gains a row for usbh_kbd_free; EVERY R0573 clause changed is listed once in
       MJ-18.2 (a) (KB-6.6's body, D7 items 1-2, KB-12.5, A3.1's K range paragraph; KB-6.5 and KB-13.2's words are not edited); R0573's T-KBD and T-CELLS are re-run UNCHANGED on the candidate (new test lines T-KBD-R and
       T-CELLS-R, MJ-13.1; AT-5; MJ-3.7), so the behaviour-preserving claim is a test. Gate 3 reads that usbh_pub_t returns in x0 (MJ-18.3 (k)).
  C3 (usb_kbd.c in MJ-2)  APPLIED: usb_kbd.c is listed with its macro-guarded changes, as the one file where a line is CHANGED and not only added, with the declaration header; the MJ-2 sentence "no line removed and none
       changed but the named exceptions" now names the exception; T-ID's cmp for the OFF keyboard image is stated to rest on every edit being under the macro.
  C4 (AT-8 against MJ-16.6 and A4.1 item 6 (d))  VERIFIED: A4.1 item 6 (d) rejects "the joystick dead on the first enumeration of every boot, WORSE than the RP2040 today"; revision 1's MJ-16.6 and the sitting plan passed that very
       case "for the joystick's reading". APPLIED as the reviewer recommends (D-3, his to confirm with the texts): a cold boot in which the Competition Pro switches identity anyway (HP2 REFUTED, FP21) is a FAIL of P5, even if
       replugging restores it. AT-8, MJ-16.6, HP2, FP21, the verdict table of the Italian sitting plan and A4.1 (new item 9, named decision A4-N2) now agree; the carve-out alternative is named as his to choose instead.
  C5 (HP2 row undecidable from the log)  VERIFIED against s2b_usbh_records.txt: #29 (port connect, hub 0.4, t=1259), #30 (hid rd=dropped), #31 (gone detach, same t), #35 (dev vid=0x0738) for the self-switch; #47 (port
       disconnect) then #48 (gone detach) for his unplug; his unplug is not in the log's clock and both end in "gone ... detach". APPLIED: HP2 REFUTED = any dev record with vid 0x0738 (plus the evidence line: a connect on the
       Competition Pro's port with no preceding disconnect); the "gone before his unplug" half is deleted (HP2, MJ-16.3). The log-side cross-check for "plugged before power-up" is added: the Competition Pro's first dev record
       belongs to a port whose first connect lies within 2,000 ms of the boot's first hub-port connect (S2b: the three first connects lay at t=234-236 ms, #10-#12); later is a hot-plug and the boot is INVALID for HP2. The
       2,000 ms is a CONVENTION of the reader, declared as such, not a measurement (open point 1 below).
  C6 (STALL on SET_PROTOCOL)  DECIDED: NOT retried. Code: usbh_ctl_result_retry returns -1 for a STALL (usb_enum.c:644-659, the test `cc != CC_STALL && C.try_ == 0u` at :652), the path R0573 uses for the keyboard (KB-7.5)
       and E15 uses; HID 1.11 gives no recovery rule (Appendix G PDF p.88 "Required"; 7.2.6 PDF p.64: both re-read by the reviewer and in the Gate 1 record, silent on a host's reaction to a STALL). MJ-6.3 states the decision,
       its price (one transient fault behind the TT, reflected as a STALL, can silence the mouse for the session) and that an HP1 REFUTED is a corrective release which may add one retry on STALL to both E18s.
  K3's sentence  APPLIED: MJ-5.5 and A4.2's K3 now carry the re-worded sentence naming usbh_ptr_init beside usbh_kbd_init ("EXACTLY FIVE ... the four usbh_kbd_cb_* statics formed in usbh_kbd_init and usbh_ptr_cb_mout formed
       in usbh_ptr_init, and nowhere else"); the escalation reading (a list change) is unchanged.
  N1  VERIFIED (#16 dev speed=ls vid=0x046d pid=0xc05a; #17 if cls=3/1/2 ep=0x81 mps=4 bint=10; #50 and #61 are epst records n=802). APPLIED in MJ-6.3.
  N2  APPLIED in MJ-4.3: a bad kbt also costs the mouse and pad; FP15 covers ptt only.
  N3  APPLIED in MJ-6.1: where E17's skip sits in the job.
  N4  no finding (the reviewer re-counted the lines); nothing to apply.
  N5  APPLIED in MJ-8.4: every frame counter is incremented after the publisher's result, said once for MJ-6 and MJ-7's "x++" sites.
  N6  VERIFIED (512 / 630 = 0.81 s; 512 / 2,130 = 0.24 s). APPLIED in MJ-8.6 and A1.2 item 3.
  N7  VERIFIED (the attach frame is pt_mount; MJ-6.5's first-run rule emits no repeat at mount). APPLIED: FP8 reads "pt_stat stays 0".
  N8  APPLIED: sheet answers 11 and 12 ("ho mosso il mouse/il joystick come chiesto"), no = INVALID (MJ-16.3, FP27, the sitting plan); FP28's case removed from the NS list.
  N9  APPLIED with C5 (the log-side cross-check); the receiver's if1/if2 dump stays information.
  N10 APPLIED in the Release Document (AT-9 HP1-HP10; the HP line; the note that IP2, IP3 and IP5 are R0573's I2, I3, I5; the gate table; the status).
  N11 APPLIED: MJ-8.4 (the tick returns at once after the guard's usbh_dead and does not publish its second group), T-PTR's case (MJ-13.1) and a mutant (MJ-13.2).
  MJ-20.4 (E1 is answered)  APPLIED: "not yet through the check" removed; E1 a recorded with its price; the register row R-USB-PADS-OTHER is renamed R-USB-OTHERPAD (the state file's name, "joysticks owed before the milestone
       closes"); docs/gate1/domande.md carries a header note that it is answered; MJ-1.2, MJ-7.12, MJ-20.2 reworded.

REVIEW DECISIONS KEPT AS DESIGN AND NOW NAMED (so that the ratification sheet lists them)
  D-2 the conditional "consulted only when ptt carries its magic": ADR-0090 A4.1 item 8, named decision A4-N1, with its reason and the way it cannot reach a delivered image unnoticed.
  D-3 the acceptance: A4.1 item 9, A4-N2 (see C4).
  D-4 the floor and the repeat on the wire: ADR-0093 A1.4 item 1, A1-N1.
  D-5 the pad without timed duties: A1.4 items 2-3, A1-N4 (words W8).
  D-6 the publisher's change in full and W9: A1.3, A1-N2.
  D-7 C1's choice: A1.2 item 2, A1-N3.
  D-8 the inherited conventions (CPI 1000, the hat's origin, C-PAD1/2, the port pair): A4-N4 and A1-N5, MJ-19.
  D-9 the ratification of A4 and A1 before any code: unchanged; MJ-20.3 lists all the named decisions (nine).
  D-1 (E1) is answered: A4-N5.

COUNTS AFTER THE REDRAFT
  Failure modes FP1-FP34 (two added; NOT SEPARABLE unchanged: FP5, FP6, FP9, FP18, FP28, FP29). Reader identities: IP1, IP1b, IP1c, IP4 (amended), IP6, IP7, IP7b, IP8, IP9, IP10, IP10b. K9 mutants: fourteen new (MK8e added).
  stat.pt[29]. Sitting answers 1-12. New tests: T-KBD-R and T-CELLS-R (R0573's, re-run).

OPEN POINTS OF THIS REDRAFT
  1. The 2,000 ms of the log-side cross-check (MJ-16.3) is a convention drawn from one record (S2b: three connects within 2 ms): the blind Gate 2 may prefer another rule or a plainer one (the first dev record's t before the first status line).
  2. usbh_pub_t returned as a two-word struct and the extern linkage are Gate 3 readings (MJ-18.3 (k)): if the compiler does not return it in x0 or a worker-range function references one of the three helpers, a flag or a ratified
     clause, never an edit of a unit.
  3. The pending slot adds usbh_ptr_hold_poll to the callers of usbh_dead (a list entry). It is a list change by the milestone's own test; the blind Gate 2 should confirm.
  4. The names T-KBD and T-CELLS, KB-6.5, KB-6.6, KB-12.5, KB-13.2 and U3/A3.1's sentence are R0573's at head 85b39078; if R0573's Gate 3 moves them, the re-base note (MJ-18.1) re-reads these clauses.
  5. Nothing was built or run; the pt[29] arithmetic (116 of 208 bytes) and the reader's new rows are hand-derived.


AFTER GATE 2 ATTEMPT 2 (2026-11-26)
===================================
Review: docs/gate2/review_2.txt (a fresh blind Sonnet 5.5): PASS WITH CHANGES; no BLOCKING finding; the escalation trigger NOT hit (hold_poll as a stager and a caller of usbh_dead is a list change: five callers of usbh_dead,
one new K8 edge, one K9 mutant). Result: spec revision 3, ADR-0090 A4 draft 3, ADR-0093 A1 draft 3. Each finding was checked against the code or the texts before it was applied; no code was written, built or run.

  C-A  CONFIRMED and APPLIED. Checked: MJ-8.5 reads free once at the top of usbh_ptr_report and the arm decision (g) is a separate call (usbh_ptr_arm_ok) with its own read, so core 0 can drain between the two (free 14 at the park,
       30 at the arm test); the only refusal left is pend_len != 0, which MJ-8.2 did not say sets held, and hold_poll arms held pipes only. APPLIED: MJ-8.2 (every refusal of the arm test is a hold, the occupied slot included, with
       the race as the reason, and the three arm sites), MJ-6.7 (d), MJ-8.10 (2) (the false sentence "a park always opens a hold episode" is replaced by "the occupied slot is itself a refusal of the arm test" and its withdrawal
       recorded in the text), ADR-0093 A1.2 items 1-2 and A1-N3; T-PTR's interleaving case (the fake core 0 advances rd one read apart, at the arm after a report, after CC_MISSED and after J_EPRESET); FP34's new signature and
       the mutant "the arm refusal for the occupied slot does not set held" (MJ-13.2).
  C-B  CONFIRMED and APPLIED. Checked: A4 draft 2's item 7 ended at "its" with the rest of the sentence after item 9. Restored: item 7 whole, then items 8 and 9 (their words unchanged). The rest of A4.1 re-read: nothing else is cut.
  N-1  APPLIED. Checked against src/hal/rpi4/usb_worker.c: usbh_worker_step runs from :183, the guard's usbh_dead(USBH_WHY_GUARD) is at :222 and the once-a-second block at :225. MJ-8.4 now states the places: after the guard and after
       R0573's usbh_kbd_hold_poll, before :225; (1) hold_poll under S.phase != USB_ST_DEAD, (2) the tick under its own S.phase != USB_ST_DEAD test, which is NOT redundant (hold_poll's stage guard can call usbh_dead); the DEAD
       tick is harmless (count 0) but the text does not rely on it. A mutant for the missing second test is added. MJ-2's row for usb_worker.c points to it; A4.2 K1 and A1.4 item 1 carry a clause. The exact lines after R0573's code are a
       Gate 3 reading (MJ-18.3 (f)); R0573's text says "each step" and no line.
  N-2  APPLIED. "WHAT IS LOST: nothing" is replaced by "nothing the glue holds": while the pipe is held the device NAKs and keeps only its newest report, so a press and its release inside one hold window fold on the device into no
       click; the window is the drain's stall (0.24 s and more, MJ-8.6) and the same exposure exists for R0573's held keyboard pipe; said plainly in MJ-8.10 (4), the reader's INFORMATION row (MJ-16.3), ADR-0093 A1.2 item 2 and A1-N3's price.
  N-3  APPLIED. The edge-group claim (MJ-8.5, A1.2 item 2) now says "armed" and states that a held pipe, a parked mouse above all, can have free < 5 and drop DEV_STATUS(0x00) at an unmount (pt_drop, a FAIL, as R0573 KB-6.6 says of a
       held keyboard pipe); FP33's recipe is stated to pre-fill the ring to free 5..14 (below 5 the case is FP11's). FP33's own row (MJ-16.4) carries the ring level.
  N-4  APPLIED (the recommended absolute anchor). The cross-check of MJ-16.3 is now: the CPro's first connect record on its hub port lies more than 2,000 ms after the `hub t=` record of that same hub. Checked in S2b: the hub's record
       is #7 `hub t=126 slot=0` and the three first connects #10-#12 are at t=234, 235, 236, 108-110 ms after it. It is one-sided (it can only raise INVALID, never CONFIRMED); with no hub parent it is not applied. The sitting plan
       (docs/gate1/sitting_plan.md line 64) is edited in step.
  N-5  APPLIED. A4.5 and the named decision A4-N6 (the mouse is driven only if SET_PROTOCOL(boot) completes; a STALL is not retried; one transient fault behind the TT can silence the mouse for the session; a corrective release may add one
       retry to both E18s), with a row in A4's Amends table for R0573's KB-7.1/KB-7.5 E18 condition; the Amends row for KB-9.5 (DEAD gains usbh_ptr_dead) is in A1's table; MJ-20.3 gains (x). The spec cited an "A4.5" for the acceptance
       (MJ-20.3 (iii)) which did not exist: corrected to A4.1 item 9 (the new A4.5 is the SET_PROTOCOL).
  N-6  APPLIED. Checked R0573's text (specs/usb_keyboard.md rev 5 at origin/r0573-gate0, KB-14.1, KB-12.5): T-KBD "the glue against R0568's fake xHCI ... extended with a keyboard device", T-CELLS "the ring's protocol on a two-phase model,
       kbt's magic protocol, stat.kb's seqlock"; the only place the publisher is NAMED is KB-12.5's ELF check (a noinline function named usbh_kbd_publish, which the check reads, it does not call). Neither text says a test calls it; the tests are not
       written. MJ-13.1 now says what "re-run unchanged" means (the files are not edited, their assertions hold) and the resolution if Gate 3 finds a call by name or a read of kb_fr through the publisher alone: a thin test-local wrapper in
       R0574's own tests/ and a dated note he ratifies (also A1.3 item 5).
  N-7  APPLIED. FP34's row declares "fed late" and "overtaken" host-only (no log signature; the model's button word and the frame order in T-PTR) and the reader's two signatures (IP10b "left standing", IP10 "fed twice").
  N-8  APPLIED. A sentence under IP10 (MJ-12.4) and in A1.2 item 2: a DEAD snapshot taken inside hold_poll's feed reads 1 with an empty slot, inside {0, 1}, and that line is a FAIL anyway.
  N-9  APPLIED. MJ-12.3, MJ-2's main.c row and MJ-18.3 (c): "no main.c edit expected" depends on whether R0573's capture block (KB-13.3: "the stat snapshot (the seqlock, retried until stable)") copies the whole 384-byte snapshot
       or the kb words one by one; if per-field, main.c gains the pt and pd reads in the same block under the macro (a dated note); a Gate 3 reading. A1.7 says the same.

THE 2,000 ms CROSS-CHECK: adopted as the reviewer recommended (absolute anchor on the hub's `hub t=` record). A1/A4 do not cite the figure; the spec (MJ-16.3), the sitting plan and the ratification sheet do.

COUNTS AFTER THIS REDRAFT
  Failure modes FP1-FP34 unchanged in number (FP34's text and FP33's recipe extended); NOT SEPARABLE unchanged. K9 mutants: fourteen new (unchanged: the two added mutants are P5's own, MJ-13.2, not K9's). Named decisions: ten in the
  spec's MJ-20.3 ((i)-(x)); A4-N1..N6 and A1-N1..N5 in the drafts.
