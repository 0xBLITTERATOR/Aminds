R0573 - GATE 1 RECORD (specification) - 2026-11-26
===================================================

Model in force: Sonnet 5.5 (claude-sonnet-5-5), the Gate 0 decision (R0573_USB_Keyboard.md "Model"; docs/gate0_research.md section 6): Sonnet for Gates 0-5. No deviation. No subagent ran. The session
read no source outside the repository and the pinned text layers (ref-notes-usb/spectxt: xHCI 1.2c, HID 1.11); no Circle, Linux or U-Boot; no WinUAE or vAmiga. Nothing was built, run or verified
(R0572's verify holds /home/francesco/aminds-build/.timing.lock); nothing on the board. Branch r0573-gate0 (pulled: up to date at 938b8a55 when this Gate 1 began).

1. WHAT WAS WRITTEN (all under releases/R0573_USB_Keyboard/)
   specs/usb_keyboard.md           the specification, revision 1: 20 sections; 95 numbered statements KB-n.m, each graded [PRIMARY]/[AHRM]/[REPO]/[OBS]/[HYP]/[INF]/[CONV]/[EXT] with its source or its
                                    reason; plus K1-K9 (the rule set, in ADR-0090 A3), AT-1..AT-9, HK1-HK10, F1-F35 (every foreseen failure with its PC injection and signature), I1-I6 (the reader's
                                    identities), O1-O9 (open points), the register rows
   docs/adr_0090_a3_draft.txt       ADR-0090 Amendment A3: the K range and K1-K9 (D4); R0568-6 lifted for AMINDS_USB_KBD; clause (c) of D16.3 amended by name; R0568-4 NOT lifted (A3.3)
   docs/adr_0086_a4_draft.txt       ADR-0086 Amendment A4, drafted against A3 AS IT STANDS ON origin/r0572-gate0 (43304419; blob 30f466fcc3), not yet in main: the producer of the keyboard's events
                                    (D1.1, D1.6, D2.5-D2.7, D2.9), A3.11's sentence on who reads rule L on the pair USB+drives (P6, his D2 a quoted verbatim as the authority), what P4 changes in the menu (nothing)
   docs/gate1/domande.md           D3 and D4, for Francesco (Italian); they have NOT been through the question check (his rule of 2026-11-25): that is the coordinator's step
   docs/gate1/sitting_plan.md      the sitting S3a's sheet (Italian, his table form: kernel, log name, outcome), with the verdict table written before the sitting
   docs/gate1_record.md            this file
   R0573_USB_Keyboard.md            its Gate 1 section and status updated (the draft's Gates table, the acceptance as revised, the notes)
   Not written: ADR-0093 (see section 4, O1). Nothing in src/ or tests/ was touched.

2. THE DECISIONS (each is the session's under "ok avvia automaticamente e non chiedermi conferma", marked [CONV] in the spec with its reason; he ratifies or changes them with the ADR texts)
   (i)    the wire: three cells kbw (core 3 writes), kbr (core 0 writes), kbt (the tables, core 0 before start); 512 data bytes (102 frames); free-running u32 indices; whole frames only, one stlr per report
          group (KB-4, KB-6.6).
   (ii)   overflow: backpressure first (a keyboard pipe is armed only when 105 bytes are free; 105 = 21 frames, the worst report, derived KB-6.7: it is 21, not Gate 0's "about 14"); drop counted as
          the last resort, whole report group, followed by am_hid_report_init so the next report re-MAKEs the keys still held (KB-6.6, KB-6.9).
   (iii)  core 0's per-call bound: 16 bytes; the loop inline in kbd_input_poll so no frozen check changes a name (KB-10.2, KB-12.5).
   (iv)   the worker rule set: a SECOND RANGE (the K range) with rules K1-K9, additive, instead of relaxing U3, U4, U6, U10 (KB-5, ADR-0090 A3.1). Core 0 builds the two 256-byte tables into a cell with a
          magic word, before ctl.start (KB-4.5, KB-10.1).
   (v)    SET_IDLE(0, indefinite) then SET_PROTOCOL(boot) per keyboard interface, steps E17 and E18, BEFORE E16 arms any pipe; a STALL to E17 is harmless, to E18 means "not driven as a boot keyboard" (KB-7).
   (vi)   the OUT data stage: new encoders beside the frozen ones (usbh_trb_setup_out, usbh_trb_data_imm, usbh_ctl_begin_out); IDT, one byte; the literals hand-derived in KB-7.7 (T-ENC-K).
   (vii)  the LED: a new job J_KBDLED, step E19; sent at every mount and at each change of the unit's lock, coalesced by reading led_want when the job starts, never retried, outcome in a note record and
          counters (KB-8).
   (viii) hot-plug: STATUS detached at the last unmount, at a keyboard pipe's disarm and (best effort) at DEAD; a hang without DEAD writes nothing (R-USB-KBD-STALL) (KB-9).
   (ix)   the counters stat.kb[20] and the status field's " kb:" tokens, " wire_rd=", the identities I1-I6 (KB-13).
   (x)    the option AMINDS_USB_KBD / AM_CORES_USB_KBD, refusal R0573-1 (needs USB_HOST), banner token " usb-kbd=on", R0568-6 lifted for it only, no new drive refusal (inherited) (KB-3).
   (xi)   the boots: two (the candidate F + USB + KBD, and the same with the core-0 probe), one visit; the rule-L row of boot 1 is a CRITERION whatever the structure check reads, measured from the start to
          "menu opened" (KB-12.2, KB-17.3).
   (xii)  the tests and failure modes: F1-F39 (F25 reserved), each with a PC injection and a signature, or declared NOT SEPARABLE in advance (F14, F33, F35, and F37/F39 as stated) (KB-17.4; F36-F39 added in section 8).
   (xiii) what was settled by his answers and nothing else: D1 a (the keyboard alone: mouse, joystick, DEV_STATUS, the descriptor walk are P5; the sitting plan goes from three sittings to four); D2 a (the
          USB image carries no DF1-DF3; the pair is P6's; A3.11's sentence restated in A4.5 with his words).

3. FINDINGS OF THIS GATE 1 (G0's findings read again against the code; items marked NEW were not in Gate 0)
   NEW-1 The worker rule set's problem is larger than Gate 0's finding 1: the units call through FUNCTION POINTERS (am_hid_key_fn, am_hid_host_fn, am_kbd_emit_fn, am_pkt_tx_fn: a blr each,
         am_packetizer.c:23-25), which U6 forbids ("no br and no blr in the range"), and the glue must form four function addresses (an adrp into .text), which U10 forbids. Gate 0 named U3, U4, U10's
         .rodata clause only; core 0 building the tables settles .rodata alone. Hence the K range (A3.1), designed to be checkable (every blr located and counted per function; the callback targets
         exactly four named functions formed in one place). This strengthens G0 section 6's "arguable point": it may be read as a change of the rule set's CONTRACT. Stated for the blind Gate 2 in A3's header
         and Consequences; the consequence is a return to Gate 1 with the coordinator's recorded decision on the redraft's model.
   NEW-2 THE BOARD-HASH IMAGE CANNOT BE BUILT BY LIFTING R0568-4 (corrected 2026-11-26, section 8): AMINDS_USB_HOST needs AMINDS_FLIP_CORE (R0568-2, src/hal/rpi4/CMakeLists.txt:858-859) and AMINDS_FLIP_CORE is
         refused with AMINDS_BOARD_HASH (refusal (16), src/hal/rpi4/CMakeLists.txt:733-734; ADR-0084 D15.3, docs/adr/0084-flip-core.md:335; R0568-4 is :864-865; the root CMakeLists.txt carries none of
         them). A hash image with the wire is a configuration WITHOUT a flip core (D15.3 prescribes exactly that), which exists nowhere: smp_entry.S's core-3 branch sits under its own #ifdef AM_CORES_USB
         (:248-258), independent of core 2's branch under AM_CORES_FLIP, so the code does not obstruct it, but no CMake combination builds it. Gate 0's finding 3 and its AT-8 Oracle row and boot 2 (the hash
         boot) therefore could not be met as written. THE FALSE PREMISE of this paragraph's first version ("two ratified decisions amended: ADR-0090 D2.2's need of the flip core, and ADR-0084 D15.3") is
         CORRECTED (the question check, docs/gate1/question_check_gate1.txt, D3 item 4): D15.3 is untouched (the hash image stays without the flip core; it would at most be annotated); what changes is
         ADR-0090 D2.2 (its need of the flip core and its refusal with the hash image) and U1's wording "AFTER the core-2 branch" (docs/adr/0090-native-usb-host-stack.md:307), and that is P6's. Resolved by
         his D3 "a: rinvio a P6 (Recommended)" (docs/gate1/risposte.md): no hash boot in R0573, ADR-0090 D2.2 and R0568-4 unchanged, the PC equivalence test (T-WIRE) stays. The R0568-6 lift (the probe) has no
         such obstacle.
   NEW-3 (answered by his D4 a, section 8) The sitting has no mouse: the wire image reads the keyboard only (the mouse and joystick are P5), so Workbench cannot be driven as G0 8.2 assumed ("type in a Shell" by opening one with the
         mouse). The typed-text and Caps Lock rows need a disk that boots to a Shell without a mouse: question D4 (his knowledge of his catalogue). The spec and the sheet carry a placeholder.
   NEW-4 usbh_ctl_result_retry returns -1 (abandon) for a STALL: E15 handles a STALL before calling it. E17 and E18 do the same (KB-7.5); otherwise a STALL to SET_IDLE (a valid answer) would abandon the
         device.
   NEW-5 The worst report is 21 frames (105 bytes), not about 14: 6 releases + 8 modifier edges + 6 presses + one RESET (KB-6.7). The ring's size (512) and the arm threshold follow from 21.
   NEW-6 An unwritten kbt cell reads as zeros and a zero keymap maps every usage to Amiga $00 (the grave key): a typing keyboard with no error. Hence the magic word (KB-4.5) and the glue's DISABLED state.
   NEW-7 The copy loops in the units can be turned into memset/memcpy by GCC at -O2: the K5 flag -fno-tree-loop-distribute-patterns (KB-3.10); a K1 finding is resolved by a flag, never by editing a unit.
   NEW-8 After a dropped report the unit's previous-report state would still list keys the guest has just been told were released: the drop re-initialises it (KB-6.6). A drop carrying a Caps Lock edge
         leaves the unit's and the guest's locks different (release_all BREAKs $62): registered R-USB-KBD-DROP, expected at 0 by KB-6.8.
   NEW-9 R0572's A3.11 and its computed default already make the USB image drive-less; no new drive refusal is needed, and the D2 a deferral changes one sentence (A4.5), not a refusal.
   G0-1 (kept) core 0 builds the tables so .rodata stays 0 in the worker's objects (KB-4.5, KB-10.1); G0-3 (kept, narrowed) the probe's R0568-6 lift (KB-3.3); G0-5 (kept) the lock survives the reset
         combo and the LED makes it visible: KB-11.5 specifies the unit's behaviour only (the A500's is undocumented: AHRM node0178, node0179) and registers it; the board answer is information.
   G9 (kept) the stale page citation (usb_host.h:161, :166 and usb_xhci.c:154 "Table 6-26, p.441"; the table is at p.431-432 in the pinned layer): a comment-only Gate 3 correction (spec 19.2). I re-read
         Table 4-7 (p.193), Table 6-26 (p.431), 6.4.1.2.2 and Tables 6-27 to 6-29 (p.432-433) in the text layer: the field positions the spec uses (IDT bit 6, DIR bit 16, TRT 17:16, Length 16:0, TD Size 21:17)
         are as stated; HID 7.2.2, 7.2.4, 7.2.6, App. B, C, F.3-F.5 are at the pages cited (62-64, 69-73, 84-85).

4. OPEN POINTS
   O1 ADR-0093 (the virtual keyboard MCU and the wire; the Amends table for ADR-0034 A2.4's rows, the packet contract, ADR-0068 D4/A1.D3, ADR-0079 D2.3, ADR-0090 D6, D11-D14) is NOT drafted: it was
      not in the assignment (the assigned drafts were ADR-0090's amendment for D4 and D2.2, and ADR-0086 A4). Without it the blind Gate 2 has no ADR to ratify for the wire itself (A2.4's sentence, Manifest 6.3).
      Its content is specs/usb_keyboard.md sections 3-13. RECOMMENDED: the coordinator asks for it (a mechanical derivation; one more pass).
   O2 D3 and O3 D4 (ANSWERED a and a, section 8): docs/gate1/domande.md, Italian, with (Recommended) options; they must pass the question check before reaching him.
   O4 The K range may be read as a change of contract (NEW-1): stated in A3's header; the blind Gate 2 decides; a return to Gate 1 costs a redraft.
   O5 ADR-0086 A4 is drafted against A3 at origin/r0572-gate0 (not in main). If R0572 does not merge first, the letter and A3.11's quoted sentence change (A4's header).
   O6 Gate 3 reads, and the spec does not guess: J_HUBCHG's control-error path for a halted EP0 (KB-8.5); the err-record grammar of steps 17-19 (R0568 SPEC 7.2); the exact CMake acceptance of the probe
      configuration with USB_KBD (KB-3.3); that the drives file on the card is ignored without AM_EXT_DRIVES (the sheet says [DEDOTTO]); the K1 list of worker calls from the glue's real calls.
   O7 HK1: a STALL behind the TT cannot be told from a reflected transaction error (KB-7.5); the receiver's behaviour decides.
   O8 The spec's section 2 lists the declared regions; the per-file declared patches of the frozen-view check (a patch per frozen-view file) are Gate 3's (none expected, KB-3.1).
   O9 R0572's merge: this Gate 1 cut no base; main moves; every cited line is re-read at Gate 3's base (spec 19.1).

5. BLOCKING
   None for Gate 1 itself. Two things are not decidable by the session and are put as questions: D3 (hash row scope) and D4 (typing disk). The blind Gate 2 cannot ratify the wire without ADR-0093 (O1).

6. WHAT THE BLIND GATE 2 SHOULD BE GIVEN
   specs/usb_keyboard.md, docs/adr_0090_a3_draft.txt, docs/adr_0086_a4_draft.txt (with the note on A3), the ratified ADR-0090 (A1, A2), ADR-0034 A2, ADR-0086 (A3 at origin/r0572-gate0) and the sources named;
   NOT this record's section 2-3 reasoning, nor docs/gate0_research.md's section 6.

7. UPDATE 2026-11-26 (later the same day): ADR-0093 DRAFTED (O1 resolved as to the text): docs/adr_0093_draft.txt (D1-D17, Amends table, conventions, hypotheses; inconsistencies found listed in its section "For the coordinator"). Number 0093 free on r0573-gate0, origin/main and origin/r0572-gate0. Not yet through the blind Gate 2; D3 and D4 still open.

8. REDRAFT 2026-11-26 (after his D3 a and D4 a: docs/gate1/risposte.md; the questions had passed the question check, docs/gate1/question_check_gate1.txt). Specification revision 2, A3 draft 2, ADR-0093 draft 2.
   Model: Sonnet 5.5, no deviation, no subagent. No code, build, test or board. Authorized sources only; nothing outside the repository and the pinned layers read (the AHRM cache for D5: node019A).
   8.1 D3 a APPLIED. No board-hash boot in R0573; the PC equivalence test (T-WIRE) stays; ADR-0090 D2.2's flip-core requirement and R0568-4 are NOT changed in R0573. The false premise ("two ratified texts
       must change") corrected where it stood: this record (NEW-2), spec KB-3.4 and R-USB-HASHUSB (and KB-12.8, 19.4, O2), ADR-0090 A3 draft (A3.3 rewritten; A3.3 (b) removed), ADR-0093 D14 item 5 and its
       lists: ADR-0084 D15.3 untouched; what P6 changes is ADR-0090 D2.2 and U1's wording. The refusals are cited with their real file, src/hal/rpi4/CMakeLists.txt:733-734 (refusal 16), :858-859 (R0568-2),
       :864-865 (R0568-4), not "CMakeLists.txt:733-734". "Transport-blind (ADR-0070)" is marked as an INFERENCE (ADR-0070 contains no such sentence; the record is taken after the bridge, D3,
       docs/adr/0070-board-hash-against-host-run.md:78-92) in KB-12.8, A3.3 and ADR-0093 D14 item 5. The row's placement is stated: P6's, on P6's hash image (Roadmap v2.4 :441), not the shipped one; the
       Roadmap's S3 row (:432) put that boot with P4, which no longer coincides with R0573 (D1 a, D3 a); the cost: a failure is found at the milestone's last release.
   8.2 D4 a APPLIED. The sitting uses a diskette booting to a Shell from /aminds/disks: his own if he has one, else a Workbench 1.3 copy with the CLI kept open that the session prepares for the card only
       (never committed; no ADF bytes in evidence; R0470's precedent, releases/R0470_Input_Integration/docs/gate4_sitting3.md:34-36); spec 17.2a. The order is fixed: select in the F12 menu (the swap only
       inserts the diskette), Ctrl-Amiga-Amiga, the Shell appears, type, Caps Lock twice (17.2, the sheet). docs/gate1/sitting_plan.md rewritten (two boots, his table form: kernel, nome log, esito da
       verificare; a section on the diskette and the order; the outcome table gains the Shell answer and the INVALID classes). Failure modes added to KB-17.4: F36 wrong diskette selected, F37 the card's copy
       is not the prepared one / no Shell (separable only if the loading line prints the diskette's hash; else NOT SEPARABLE from F38 and told apart by his answer; INVALID, never a keyboard FAIL), F38 wrong
       order (a RESET with no swap line before it, or a swap with no RESET after), F39 the keymap's form factor (information, NOT SEPARABLE by the log). KB-17.3's INVALID class gains the same causes and the
       answer "la Shell e' comparsa". Gate 3 reads the exact swap/loading line the image prints; the spec does not guess it.
   8.3 ADR-0093's "For the coordinator" items: 1 RESOLVED (the Release Document's Scope items 1 and 5, AT-4 and AT-8, the design-decisions list (iii) and (x), the acceptance note and the Gates table rewritten to
       match the spec); 2 RESOLVED (ADR-0090 D6.1 cited, not amended: the OUT data stage uses immediate data, KB-7.6, A3.4; spec O1); 3 RESOLVED (D14.4 added to the spec's O1 as an annotation); 7 RESOLVED
       (KB-4.2 now cites KB-6.7; KB-6.5 states the stage array is 128 bytes and holds at most one report's group of 105 bytes, 110 = 105 + a 5-byte STATUS which never shares a call with a report).
       Items 4-6 are left AS STATED in ADR-0093 and are OPEN FOR THE BLIND GATE 2: (4) ADR-0068 A1.D3 (:876) names no UART and kbd_input_poll is not in the host group: an annotation only, Gate 2 may find no
       edit needed; (5) the contract's amended sections 1, 3 and 6 have no KB statement giving their final wording (Gate 3 writes the notes); (6) the contract's "reverse channel ... reserved, out of scope for v1"
       is read by the draft as not used by kbr.rd [INF]: confirm or strike.
   8.4 D5 (new, open): the ISO or ANSI keymap, appended to docs/gate1/domande.md (Italian; options a ISO (Recommended) / b ANSI; grounded in firmware/rp2040/src/main.c:70-74, 506-507,
       src/hal/usbhid/am_keymap.c:113-116 and 130-135, AHRM node019A, HUT 1.7). It has NOT been through the question check. Until he answers, the ISO constant stands (KB-10.1, ADR-0093 D4 item 4); spec O10, F39.
   8.5 FOR THE BLIND GATE 2: the same inputs as section 6, with the spec at revision 2 and the A3 and ADR-0093 drafts at draft 2. Open or BLOCKING for it: ADR-0093 items 4-6 (above); the arguable point NEW-1
       (O4: the K range as a possible change of the rule set's contract; consequence a return to Gate 1); the spec's O6/O9 items Gate 3 reads (J_HUBCHG's halted-EP0 path, the err-record grammar of steps 17-19, the
       CMake acceptance of the probe configuration with USB_KBD, that the drives file is ignored without AM_EXT_DRIVES, the K1 list of worker calls); that ADR-0086 A4 is drafted against R0572's A3 not yet in
       main (O5). Not BLOCKING: D5 (it changes a constant's choice, not the structure). No BLOCKING item for Gate 1.
