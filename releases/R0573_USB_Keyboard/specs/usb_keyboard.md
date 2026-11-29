SPEC - R0573 *the USB keyboard end to end* (P4 of Native USB Input): Gate 1's technical specification
=======================================================================================================

Status: revision 5 (2026-11-26, the narrow redraft after the blind Gate 2 attempt 3, PASS WITH CHANGES: docs/gate2/review_3.txt; dispositions in docs/gate1_record.md section 11: M1 the status line's captures (KB-13.3-13.5), M2 the DEAD order (KB-9.5), M3 the no-store clause's own tag X3 (KB-5.7), M4 its mnemonic check, M5 the period and the 2 s); revision 4 (2026-11-26, the narrow redraft after the blind Gate 2 attempt 2, BLOCKED on N1: docs/gate2/review_2.txt; dispositions in docs/gate1_record.md section 10: N1 the safety argument of the exception, N2 I1b/I1c, N3-N7); revision 3, 2026-11-26 (the redraft after the blind Gate 2 attempt 1, BLOCKED: docs/gate2/review_1.txt, findings B1, B2, C1-C13 and its list of his decisions; each finding's disposition, applied or rejected with
  evidence, is docs/gate1_record.md section 9. Revision 2 was the redraft after his D3 a and D4 a, docs/gate1/risposte.md; revision 1 the same day's first Gate 1), DRAFT for the blind Gate 2 attempt 2 (the changed clauses, as R0566's
  attempt 2 read them). Texts only: nothing was built, run or verified (R0572's verify holds the timing lock), nothing was run on the board and none will be by this session. Next: Gate 2 attempt 2, then his ratification of the ADR texts
  (ADR-0090 Amendment A3, ADR-0086 Amendment A4, and ADR-0093 - see section 20, O1), BEFORE ANY CODE (ADR-0034 A2.4; Manifest 6.3).
Model in force: Sonnet 5.5 (claude-sonnet-5-5), the Gate 0 model decision (R0573_USB_Keyboard.md "Model"; docs/gate0_research.md section 6): Sonnet for Gates 0-5. No
  deviation; the redraft after Gate 2 attempt 1 also ran on Sonnet, the coordinator's recorded decision (the defects are text gaps the Sonnet review caught and attempt 2 re-checks them). No subagent ran.
Authority (Manifest 11.1): the Manifest, then the Release Document, then this specification. ADR-0090 (with A1, A2) and ADR-0034 (with A2) govern the USB host and the
  link; where this file and a ratified ADR disagree the ADR wins and this file is fixed. This file proposes amendments (docs/adr_0090_a3_draft.txt, docs/adr_0086_a4_draft.txt);
  they bind only once ratified.
His decisions that bind it (docs/gate0/risposte.md, verbatim there):
  D1 "a: solo tastiera (Recommended)"  - R0573 is the keyboard alone; mouse and joystick are P5, a release of their own; the Roadmap's sitting plan goes from three to four.
  D2 "a: rinvio a P6 (Recommended)"    - R0573's USB image is the shipped configuration WITHOUT DF1-DF3; the pair USB+drives is planned and read by P6.
  D3 "a: rinvio a P6 (Recommended)"    - no board-hash boot in R0573; the equivalence is shown on the PC (T-WIRE); P6 reads the board Oracle with the USB keyboard on its own hash image.
                                       ADR-0090 D2.2's need of the flip core and R0568-4 are NOT changed in R0573.
  D4 "a: dischetto con la Shell (Recommended)" - the sitting uses a diskette that boots to a Shell from /aminds/disks: his own if he has one, else a Workbench 1.3 copy with the CLI kept
                                       open that the session prepares for the card only (never committed, no ADF bytes in any evidence; R0470's precedent). Order: select in the F12 menu,
                                       Ctrl-Amiga-Amiga, the Shell appears, type, Caps Lock twice.
  and, from the milestone: "decisione b" (Circle consult-only), Q1-Q10 and N1-N7 as recommended, "dobbiamo ridurre al minimo e all'essenziale i run sulla board", and his rule of
  2026-11-25 (rule 3): every foreseen failure of a sitting is injected on the PC and shown distinguishable BEFORE an image is delivered.

Citation forms. "G0 n.m" = docs/gate0_research.md. "R0568 SPEC n" = releases/R0568_USB_Enumeration/specs/usb_host.md revision 7. "ADR-0090 Dn" = docs/adr/0090-*.md on main.
  "A3.11" = ADR-0086 Amendment A3 (R0572) at origin/r0572-gate0 (head 43304419; docs/adr/0086-disk-menu.md blob 30f466fcc3), NOT yet in main. xHCI = Intel 868295 rev 1.2c,
  the text layer's page markers = the document's page numbers (G0 G9). HID = HID 1.11 (sha256 206272da...5d36), PDF page numbers (printed = PDF - 10). HUT = HID Usage Tables 1.7.
  USB 2.0 = the usb.org package, PDF pages. AHRM = the ADCD 2.1 HTML cache, node numbers. Line numbers of the code are at main 916b033b (= 309cece5 for src/).
Grades (as G0): [PRIMARY] a source ADR-0088 S1 makes primary, read at the cited page; [AHRM]; [REPO] this repository at the pin; [OBS] a board observation on record; [HYP] to be read
  on the board; [INF] an inference of this text; [CONV] a convention proposed, with its reason (Manifest 7.2, No Magic); [EXT] hypothesis-grade (ADR-0088 S2), describes today's RP2040
  path only. A statement without a grade is a decision of his (D1, D2) or a restatement of ratified text. Statements are numbered KB-<section>.<n> and are each testable by the check
  named in section 14 or by the sitting of section 17; none rests on an [EXT] source alone.
No line of Circle, Linux or U-Boot is consulted, copied or paraphrased by this text (G0 header). WinUAE and vAmiga were not consulted: the Amiga side of P4 changes nothing the guest sees.

Contents
  1  Scope
  2  Files and declared regions
  3  The build option, its refusals, the one input source
  4  The shared cells: the wire, the tables, the counters
  5  The units on core 3 and the rule set (the K range)
  6  The virtual keyboard MCU: the glue (usb_kbd.c)
  7  The class requests and the control encoders (the OUT data stage)
  8  The Caps Lock LED
  9  Hot-plug, removal, DEAD
 10  Core 0: the tables, the drain, the status line
 11  F12, the filter, Caps Lock, the reset combo
 12  Identity, structure and rule L; the frozen checks amended where they live
 13  Reporting: the records, the counters, the identities the reader checks
 14  The host tests, the mutants
 15  Acceptance AT-1..AT-9
 16  The hypotheses HK1-HK10
 17  The sitting S3a and every foreseen failure
 18  The register
 19  Gate 3's order of work, and the corrections owed
 20  Open points


1. SCOPE
--------

KB-1.1  R0573 carries a USB boot keyboard (interface class 3, subclass 1, protocol 1) on the Pi's own USB, behind the internal hub (R0568), to the guest: the six portable
        units run on core 3 as the virtual keyboard MCU, their frames cross to core 0 on the virtual wire, core 0 drains them into the existing bridge; F12, the Caps Lock LED
        (SET_REPORT) and hot-plug work as on the RP2040 path. [Roadmap v2.4 9B, P4's row; ADR-0034 A2.2 (3), A2.4]
KB-1.2  Mouse, joystick, the pointing duties (DEV_STATUS once a second, a pointing sample at least every 8 ms), the report-descriptor walk and the Competition Pro's two identities
        are P5's. [his D1 a] Reports from every non-keyboard interface are counted (xfer, as today) and dropped. [ADR-0090 D11.2 as P3 shipped]
KB-1.3  Out of scope: the default switch and the acceptance on the shipped image (P6); removal of the RP2040 path (R-USB-RP2040-OUT); any change to src/machine/, include/aminds/,
        reference/, the Oracle, the Frozen Reference, the packet frame, the keymap and the behaviour of the six units; a model of the A500 keyboard's reset (undocumented: AHRM node0178,
        node0179 [AHRM, G0 K9]); non-boot keyboards (report-protocol-only, NKRO bitmaps); a second keyboard's separate state (R-USB-KBD-MULTI); USB 3, interrupts, the GIC.
KB-1.4  R0573's USB image is the shipped configuration without DF1-DF3: AMINDS_EXT_DRIVES's computed default is OFF with AMINDS_USB_HOST ON (A3.11; ADR-0091 A1.2) and R0572-1
        refuses the pair when both are explicit; neither is changed here. [his D2 a] The pair is P6's (R-XD-USBXD, owner P6).
KB-1.5  A keyboard whose interface answers SET_PROTOCOL(boot) with a STALL is not driven as a boot keyboard (section 7). A device that offers only the report protocol is not driven. [CONV:
        the units decode the 8-byte boot format alone, am_hid_report.h AM_HID_REPORT_LEN; H6 "shall support the Set_Protocol request"]
KB-1.6  The Pico stays plugged and powered with nothing attached and is never reflashed; with the option on, UART0 RX is not read by the guest path. [G0 4.1; milestone standing constraint]


2. FILES AND DECLARED REGIONS (rule 3)
--------------------------------------

New, built only with AMINDS_USB_KBD=ON:
  src/hal/rpi4/usb_kbd.c        the glue (section 6): the five extern entry points usbh_kbd_init, usbh_kbd_mount, usbh_kbd_unmount, usbh_kbd_report, usbh_kbd_dead, the
                                four static callbacks usbh_kbd_cb_key, usbh_kbd_cb_host, usbh_kbd_cb_emit, usbh_kbd_cb_tx, and the worker-side helpers usbh_kbd_arm_ok, usbh_kbd_hold_poll,
                                usbh_kbd_led_byte (every extern function of the file is named usbh_kbd_*)
Edited, every added line under #ifdef AM_CORES_USB_KBD (C) or inside if(AMINDS_USB_KBD) (CMake), no line removed and none changed but: the ONE CMake directive line named below (the R0568-6 condition), the
  comment-only corrections of KB-19.2, and the one line of usb_enum.c named in KB-7.6 (the direction inference), which becomes a conditional-compilation pair (the line unchanged in the OFF text):
  src/hal/rpi4/usb_cells.h      the three cells and the stat counters (section 4); the sizeof assertion of the block conditional on the macro; the note subjects KBT, KBDPROTO, LED, KBSTAGE and the DEAD why KBD, each APPENDED
                                to its enum (KB-13.1, KB-6.5)
  src/hal/rpi4/usb_host.h       RT_H2D_CLS_IF 0x21, RQ_SET_REPORT 9, RQ_SET_IDLE 0x0A, RQ_SET_PROTOCOL 0x0B, TRB_TRT_OUT 2, J_KBDLED, the pipe record's kbd and held flags, the
                                declarations of the new encoders and entry points; the op record's reserved byte rsv0 named dout (KB-7.6)
  src/hal/rpi4/usb_xhci.c       usbh_trb_setup_out, usbh_trb_data_imm (section 7); the stale page citation of line 154 corrected (section 19)
  src/hal/rpi4/usb_enum.c       E17, E18 (the class requests, before E16's arming), the report dispatch in usbh_pipe_event, usbh_ctl_begin_out, J_KBDLED, the mount call at E16,
                                the unmount call on the removal path and on a pipe's disarm; usbh_ctl_begin's store of dout = 0 and the fail_dir line of usbh_enum_xfer_event (KB-7.6); the three arm sites of a keyboard pipe
                                (E16's loop, the CC_MISSED re-arm, the J_EPRESET re-arm), each through usbh_kbd_arm_ok (KB-6.9)
  src/hal/rpi4/usb_worker.c     usbh_kbd_init's call after the start word is read, the held-pipe poll in usbh_worker_step, the job purge's J_KBDLED case, usbh_dead's call to usbh_kbd_dead,
                                the glue's state inside usbh_state
  src/hal/rpi4/usb_boot.c, usb_boot.h   core 0: the tables built before B8's store-release of ctl.start (KB-10.1); the status field's " kb:" tokens (KB-13.3); the record printer's extra keys for the new notes, note_name's four new cases and why_name's
                                one (KB-13.1)
  src/hal/rpi4/kbd_input.c      kbd_input_poll's wire body (KB-10.2) in place of the UART loop; a counter and its accessor (KB-10.4)
  src/hal/rpi4/main.c           ks_on_status gains the capture block at its start (KB-13.3) and the input block gains " wire_rd=" (KB-13.4); no other hunk (the drain's call sites ks_drain, hal_wait_cb, ks_field are untouched)
  src/hal/rpi4/CMakeLists.txt   the option, R0573-1, the lift of R0568-6 (the one directive line "if(AMINDS_USB_HOST AND AMINDS_CORE0_PROBE)" gains " AND NOT AMINDS_USB_KBD"), the
                                sources and their flags (KB-3.10; am_keymap.c and am_hostmap.c take -fno-lto, KB-5.7), the banner token
  CMakeLists.txt (root)         R0573's test block appended after the last frozen release's block (R0572's, once merged), the verify DEPENDS line
  tests/                        check_usb_worker.sh and usb_worker_scan.py (the K range, ADR-0090 A3), check_cck_structure's callers as KB-12, check_uart_overrun.sh,
                                check_input_integration.sh, check_component_observation.sh (only if a name changes; KB-12.5), check_cores_default.sh if it lists options, r0542_frozen_view.py
                                (no patch expected: AM_CORES_USB_KBD resolves OFF by the AM_CORES prefix, KB-3.1)
  tools/                        check_rpi4_driver_syntax.sh and check_rpi4_boot_image.sh (the new object; the banner token)
  releases/R0566_USB_Sources_And_Move/tests/host/check_usbhid_move.sh   row M6 amended by name (KB-12.6)
  releases/R0568_USB_Enumeration/tests/host/ check_usbh_refusals.sh and the structure check's clause (c) amended where they live (KB-12.4, KB-12.7)
  docs/adr/0090 (A3), 0086 (A4), 0093 (new), 0034, 0068, 0079, packet_contract_rp2040_pi.md (the Amends of section 20, O1); NATIVE_USB_INPUT_MILESTONE_STATE.md; CLAUDE.md item 1's table.
Not edited (T-ID proves it for the OFF images): src/machine/, include/aminds/, reference/, src/hal/am_input_bridge.c, the six units' sources (src/hal/usbhid/), the firmware.
Shared with R0572 (G0 5.2): the root CMakeLists.txt's verify DEPENDS line, tests/check_component_observation.sh, tests/r0542_frozen_view.py, tools/check_rpi4_boot_image.sh, the
  neighbourhood of the AMINDS_USB_HOST block in src/hal/rpi4/CMakeLists.txt, docs/adr/0086, the state files, CLAUDE.md's table. Integration order (CONCURRENT_RELEASE_PROTOCOL rule 4):
  R0572 first, Gate 3 cut from main AFTER R0572's freeze-merge (G0 5.3 (2)); this text assumes it. Gate 3 re-reads every cited line at its base and records each shift (19.1).


3. THE BUILD OPTION, ITS REFUSALS, THE ONE INPUT SOURCE
-------------------------------------------------------

KB-3.1  AMINDS_USB_KBD (CMake option, default OFF) defines AM_CORES_USB_KBD=1. The macro begins AM_CORES because tests/r0542_frozen_view.py resolves exactly the AM_CORES\w*
        conditionals OFF in the files it views [REPO ADR-0090 D2.1's reason, the same mechanism]. [CONV]
KB-3.2  R0573-1 (FATAL_ERROR, in the file's form, naming the fix): AMINDS_USB_KBD=ON without AMINDS_USB_HOST=ON is refused - the keyboard is read by core 3's worker. [CONV]
KB-3.3  R0568-6 (AMINDS_USB_HOST with AMINDS_CORE0_PROBE) is LIFTED for AMINDS_USB_KBD only: the condition becomes AMINDS_USB_HOST AND AMINDS_CORE0_PROBE AND NOT AMINDS_USB_KBD, so
        the USB-host-only image keeps the refusal. Reason: the probe's "drain" slot measures what the wire costs core 0 (HK6), which needs the probe and the wire in one image. [ADR-0090 A3.2]
KB-3.4  R0568-4 (AMINDS_USB_HOST with AMINDS_BOARD_HASH) is NOT lifted in R0573 and no board-hash image carries the wire in R0573 (his D3 "a: rinvio a P6 (Recommended)"). The facts [REPO]:
        R0568-2 (src/hal/rpi4/CMakeLists.txt:858-859) makes AMINDS_USB_HOST need AMINDS_FLIP_CORE; refusal (16) (src/hal/rpi4/CMakeLists.txt:733-734, ADR-0084 D15.3, docs/adr/0084-flip-core.md:335:
        "the hash image has no presentation window and is built with the flip core off (refused with the option)") refuses AMINDS_FLIP_CORE with AMINDS_BOARD_HASH; R0568-4 is
        src/hal/rpi4/CMakeLists.txt:864-865 (message: "the hash image must not be perturbed (ADR-0090 D2.2)"). (The root CMakeLists.txt carries none of these refusals.) Lifting R0568-4 alone
        therefore builds nothing: R0568-2 still demands the flip core and refusal (16) still refuses it with the hash. The image the Roadmap's acceptance needs (Roadmap v2.4 :441, "the board Oracle
        PASSES on Workbench 1.3's board-hash form with typed input") is a hash image WITH the USB host and core 3's worker and WITHOUT a flip core, a configuration that exists nowhere. CORRECTION of
        revision 1 (the question check, docs/gate1/question_check_gate1.txt, D3 item 4): revision 1 said "two ratified decisions must be amended (ADR-0090 D2.2 and ADR-0084 D15.3)". That was
        wrong: the configuration has no flip core, which is exactly what D15.3 prescribes, so D15.3 is UNTOUCHED (at most annotated, because "the board hash covers the same machine as before"
        would be re-argued with a live core 3). What P6 will have to change is ADR-0090 D2.2 (its need of the flip core, R0568-2, and its refusal with the hash image, R0568-4) and U1's wording
        "AFTER the core-2 branch" (docs/adr/0090-native-usb-host-stack.md:307), which in an image without a core-2 branch has nothing to follow; plus a new CMake combination, a new justification
        that the hash is not perturbed by a live core 3 (HK10) and a boot. The code does not obstruct it: smp_entry.S:248-258 places core 3's branch under its own #ifdef AM_CORES_USB, independent
        of the #ifdef AM_CORES_FLIP branch before it. None of that is R0573's; ADR-0090 D2.2 and R0568-4 stay as ratified. [REPO, INF]
KB-3.5  The inherited refusals stand unchanged: R0568-1 (USB_PROBE), R0568-2 (FLIP_CORE), R0568-3 (KICKSTART_ROM), R0568-5 (CORES_K); R0572-1 (EXT_DRIVES explicit with USB_HOST) and
        the computed default (EXT_DRIVES OFF when USB_HOST is ON). No refusal is added for the drives: they are refused through USB_HOST. [his D2 a; A3.11]
KB-3.6  ONE INPUT SOURCE (ADR-0034 A2, A5): with the option, kbd_input_poll has the wire body and NO reference to uart0_getc_nb; without it, the UART body and no reference to the
        wire's cells. No option selects the UART path: it is simply the body the macro does not select, so no refusal exists for "wire with the UART path". The R0422 bring-up stage's
        kbd_ingest_loop (main.c:3999-4017) is not a Kickstart path and is unchanged; the ELF check of KB-12.5 allows uart0_getc_nb there and nowhere else in main.c's input path. UART TX
        (console, capture) is untouched; its RX is not read by the guest path. [REPO main.c:3140-3165, 3803, 3999-4017; ADR-0034 A2.6]
KB-3.7  The banner token " usb-kbd=on" follows " usb-host=on" and precedes " disk=" (ADR-0090 D2.4's slot; the options are not mutually refused). `message(STATUS "R0573 usb kbd: ON")`
        is the build scripts' witness (R0568's form). [CONV]
KB-3.8  With the option OFF every image is byte-identical to the same image built from the base B (the commit Gate 3 is cut from, after R0572's merge): F (shipped), H (board hash),
        the bootstrap default, R0567's probe image (-DAMINDS_USB_PROBE=ON), the core-0 probe image (-DAMINDS_CORE0_PROBE=ON) and the USB-host image (-DAMINDS_USB_HOST=ON), kernel8.img
        and the ELF, cmp, by R0566's differential method as R0568 SPEC 9 applied it; no default ELF holds a symbol of the wire (T-ID, KB-14.1). [U8; the milestone rule "Default
        images byte-identical until P6"]
KB-3.9  With the option ON the images that change are exactly the candidates: F + USB_HOST + USB_KBD, and the same with AMINDS_CORE0_PROBE. The USB-host-only image does not change
        (the cells' extension, the stat counters and every edit are under the macro, KB-4.1). [T-ID]
KB-3.10 Sources and flags under if(AMINDS_USB_KBD): usb_kbd.c; ../usbhid/am_hid_report.c, am_kbd_state.c, am_packetizer.c, am_hid_mount.c (the four unit objects of the K range) and
        am_keymap.c, am_hostmap.c (core 0's, KB-10.1; outside the K range but for the ONE function of KB-5.7). usb_kbd.c and the four unit objects take the worker's compile options -fno-lto, -mno-outline-atomics,
        -fno-jump-tables, -fno-tree-switch-conversion, and ADD -fno-tree-loop-distribute-patterns (so that no copy or clear loop is turned into a memset or memcpy call) and -fno-optimize-sibling-calls (so that a call
        through a pointer in tail position, such as emit's s->emit(s->ctx, o) or emit_usage's on_key(ctx, amiga, down), stays a blr + ret and is not turned into a br at -O3, src/hal/rpi4/CMakeLists.txt:76; K2 counts
        both forms in any case); a K1 or K2 finding is resolved by a flag, never by an edit of a unit. am_keymap.c and am_hostmap.c take -fno-lto, so that the exception of KB-5.7 is read from a plain object whose
        symbols are the source's names. [REPO CMakeLists.txt:1034-1037; CONV]


4. THE SHARED CELLS: THE WIRE, THE TABLES, THE COUNTERS
-------------------------------------------------------

KB-4.1  Under AM_CORES_USB_KBD usb_cells_t gains three cells after logr (offsets and sizes _Static_assert'ed; without the macro the block is 8,960 bytes as R0568 froze it):
          kbw  at 8,960, 640 bytes: writer core 3, reader core 0: wr (uint32, bytes written, free-running mod 2^32) at offset 0, reserved to 128, data[512] at offset 128;
          kbr  at 9,600, 128 bytes: writer core 0, reader core 3: rd (uint32, bytes consumed) at offset 0, reserved to 128;
          kbt  at 9,728, 640 bytes: writer core 0 BEFORE ctl.start, reader core 3: magic (uint32) at 0, form (uint32) at 4, reserved to 128, keymap[256] at 128, hostmap[256] at 384;
        the block is 10,368 bytes. Each cell is 128-byte aligned, a multiple of 128 bytes, ONE (writer, reader) pair, no other object on its lines. [ADR-0075 D5 as ADR-0090 D6.4 and
        Amends row 11 amend it; ADR-0079 D2.3; CONV: the wire's own cells are the log ring's twin, usb_cells.h:70-85, in the same direction]
KB-4.2  The wire is a byte ring of 512 bytes (102 whole frames and 2 bytes). Indices are free-running uint32; a byte's position is index & 511; free = 512 - (wr - rd). [CONV: the derivation fixes only a
        MINIMUM, one worst report (KB-6.7: 100 bytes), which the arm test of KB-6.9 enforces; 512 is a convention, the smallest power of two that holds four worst reports (400 bytes), so that a core 0 that is a few
        milliseconds late never reaches the room test; any power of two from 256 up would be correct, and changing it touches this constant and the layout assertions of KB-4.1 only. The downstream port queue holds
        4,096 events, kbd_input.c:57-61, so core 0's drain is never the limit]
KB-4.3  Producer (core 3): ldar rd; check room; plain stores into data[]; then ONE stlr of wr advanced by the bytes written, after the data stores. Consumer (core 0): ldar wr; read
        bytes; THEN stlr rd advanced by the bytes consumed. No read-modify-write instruction on any cell (U8). Neither core does cache maintenance on the cells: Normal Write-Back, Inner
        Shareable, coherent (ADR-0090 D6.4). [REPO usb_cells.h:5-12]
KB-4.4  Frame discipline: the producer publishes whole 5-byte frames only; wr is therefore always a multiple of 5 (mod 2^32: the uint32 wraps every 2^32 bytes, which is not a multiple of 5; unreachable in practice, 860 million frames; kb_wr == 5 * kb_fr (mod 2^32), KB-13.5 I1), and the consumer never sees a half frame
        by construction; the bridge's resync stays a defence, not a path (am_input_bridge.c:182-203). [CONV]
KB-4.5  kbt.magic is 0x4B425431 ("KBT1"), stored with stlr by core 0 AFTER keymap[] and hostmap[] and BEFORE the store-release of ctl.start. Core 3 reads it after ldar of ctl.start
        (the ctl cell's own pattern: xhci_cpu_base, usb_worker.c:187). If it is not 0x4B425431 at usbh_kbd_init the glue is DISABLED: one note record (what=kbt), kb counters at 0, no keyboard
        pipe is flagged, the host stack is otherwise unaffected. Reason: an unwritten cell reads as zeros, and a zeroed keymap maps every usage to Amiga code 0x00 (the grave key, a valid
        code, am_keymap.h AM_KEY_GRAVE), which would type without any error. [CONV; No Magic: the constant has this reason]
KB-4.6  stat gains kb[21] (uint32, 84 bytes of the 292 reserved bytes: 384 - 13*4 - USB_SLOTS*4 - USB_SLOTS; the member's size stays 384; offsets _Static_assert'ed), published through the same seqlock as the other
        counters; the index list is KB-13.2. the last word, index 20 (kb_wr), is the producer's OWN copy of the last wr it stored with stlr: the snapshot is published at core 3's start and once a second (usb_worker.c:190-208, 226-229), so
        the identities that compare the live wr with a published count must use a count of the same snapshot (KB-13.5). [CONV]
KB-4.7  usbh_state gains the glue's state (section 6): about 340 bytes (one am_hid_report_t, one am_hid_mount_t, one am_kbd_mcu_t, one am_packetizer_t, the 128-byte stage, the LED and hold fields, the key
        callback and the host sink built once at init (KB-6.2), the pointers to the cells); the tables are NOT copied into it (they are read through the pointer to kbt). sizeof(usbh_state_t) % 128 == 0 stays (D6.3). [CONV]
KB-4.8  The unit objects and usb_kbd.o define no .data, .bss or .rodata (K4): all state lives in usbh_state. The one read-only object core 3 may read, k_modifiers of am_keymap.o, is KB-5.7's named exception
        and lies in no unit object. [CONV; ADR-0090 A3.1 K4]


5. THE UNITS ON CORE 3 AND THE RULE SET (THE K RANGE)
-----------------------------------------------------

KB-5.1  FINDING (this Gate 1; it enlarges G0's finding G2; amended by Gate 2 attempt 1, B1). ADR-0090 D4's rule set does not admit the units as written, and the reason is not only U3, U4 and U10 that G0 named:
        (a) U3: the units' function names begin am_ and their statics have other names; (b) U4: the units include aminds/am_packet.h and the unit headers; (c) U6 forbids br and blr
        in the range, and the units CALL THROUGH FUNCTION POINTERS by construction (am_hid_key_fn, am_hid_host_fn in am_hid_report_feed; am_kbd_emit_fn in am_kbd_state.c's emit;
        am_pkt_tx_fn in am_packetizer_send, am_packetizer.c:23-25), each a blr, or a br where the call is in tail position and sibling-call optimisation is on (am_kbd_state.c:5-13 emit, am_hid_report.c:71, 76) [REPO]; (d) U10 admits an adrp only
        into usbh_dma and usbh_state, and the glue must form four function addresses (the callbacks) to hand the units, an adrp into .text; (e) the units call ONE function of the tables' file: am_hid_report.c's
        diff_modifiers calls am_keymap_modifier (am_hid_report.c:112, from am_hid_report_feed on every report), defined in am_keymap.c:145-147, which reads the 8-byte static const table k_modifiers (am_keymap.c:119-122), a .rodata
        object of am_keymap.o [REPO]. The Gate 0 design (core 0 builds the 256-byte tables so that .rodata stays 0 in the units' objects) is kept and settles the two 256-byte tables; it does not settle (e), U6 and U10's
        function-address clause. [REPO: am_hid_report.h:36-44, am_kbd_state.h:41-46, am_packetizer.h:16-27]
KB-5.2  Decision [CONV, the session's, for the blind Gate 2 and his ratification; ADR-0090 A3.1]: the worker's range and its rules U1-U12 are NOT relaxed. A second range, THE K RANGE,
        is added with its own rules K1-K9, one named exception (KB-5.7) and eight entry points; the worker range ends at any call to an extern usbh_kbd_* function, and the K range is the closure of those functions. Both are checked by
        tests/check_usb_worker.sh on the linked ELF with the same --selftest discipline. What the K range keeps of U1-U12: U5 (system registers), U7 (cache maintenance), U8 (no
        exclusives, no LSE), U9 (no peripheral address), U11 (never prints, never configures) and U12 (the stack) apply to the UNION of the two ranges unchanged; U2 is the assembly's.
        What differs: U3, U4, U6 and U10 are replaced, for the K range only, by K1-K4 and K7. The alternative (relax U3, U4, U6, U10 in place for the whole range) is rejected: it removes
        "closed call graph" and "no indirect call" from the code that talks to the controller, for the benefit of 600 bytes of keyboard logic. [Whether adding a range is a change of the
        rule set's CONTRACT rather than of its list was G0 section 6's arguable point. Gate 2 attempt 1 judged it a change of the LIST (docs/gate2/review_1.txt, NEW-1/O4): K1-K4 and K7 re-establish what U3, U4, U6 and U10 exist for (every
        instruction core 3 executes belongs to a statically enumerated, ELF-checked set; it forms only allow-listed addresses; it touches no peripheral, no machine state and no other core's state but the cells; its stack is bounded;
        it never prints or configures) by other proofs, on a larger enumerated set, and the worker's guarantee for the stack code is untouched; with the caveat that the rules be satisfiable by the unmodified units, which B1, C2 and C3 found
        they were not as drafted, and which this revision repairs. The judgement is his to ratify with A3; if he reads it as a change of contract the release returns to Gate 1.]
KB-5.3  The K rules, in one line each (the text and the self-test mutants are ADR-0090 A3.1; the check is the ELF check). EIGHT ENTRY POINTS end the worker's range and open the K range: usbh_kbd_init,
        usbh_kbd_mount, usbh_kbd_unmount, usbh_kbd_report, usbh_kbd_dead (KB-6), usbh_kbd_arm_ok, usbh_kbd_hold_poll and usbh_kbd_led_byte (the worker-side helpers, KB-2).
        K1 closed call graph: every direct branch target (bl, or a b to another function) leaving a function of the K range is in: the functions of usb_kbd.o; the functions of the four unit objects; THE ONE function
           am_keymap_modifier of am_keymap.o (the exception, KB-5.7); and a CLOSED list of six worker functions, written literally in the check, each with its reason: usbh_log (the KBT and KBSTAGE notes), usbh_job_push and
           usbh_job_queued (the LED job, KB-8.2), usbh_pipe_arm (KB-6.9), usbh_buf8 (the report copy, KB-6.4 (b)), usbh_dead (the stage guard, KB-6.5). The glue calls no clock and no usbh_hw_ accessor (it measures no time).
           A name outside the list is a failure; a name that Gate 3's reading finds missing is a DATED NOTE he ratifies, never an edit of the check (KB-19.3). usbh_dead is called only from usbh_kbd_mount, usbh_kbd_unmount and
           usbh_kbd_report, never from a callback and never from usbh_kbd_dead's closure (the premise of K8's acyclicity; DEAD's own call of usbh_kbd_dead is the worker's, KB-9.5). No memset, memcpy or compiler helper;
           clone suffixes resolved.
        K2 indirect transfers of control: blr xN, and br xN (a br through a register other than x30 is a call through a pointer in tail position), appear ONLY inside the four unit objects, at a fixed LITERAL total per function
           (am_hid_report_feed and its statics; the emit function of am_kbd_state.c; am_packetizer_send), the counts read at Gate 3 from the units' source (one per call site through a pointer) and written into the check as
           U5's constants are; usb_kbd.o contains none, and neither does am_keymap_modifier. The rule is "calls through pointers", not "blr": K5's -fno-optimize-sibling-calls is expected to make them all blr, and the rule does
           not depend on it. A br in a function that has no budget is a failure (no jump tables: -fno-jump-tables, -fno-tree-switch-conversion).
        K3 callback closure: the function addresses formed (adrp + add of a .text symbol, or adr) in the K range are exactly the four usbh_kbd_cb_* statics, formed in usbh_kbd_init and nowhere else (the glue stores the key
           callback and the host sink in usbh_state there, KB-6.2, and later calls LOAD them); the unit objects form none. So the target of every indirect transfer of K2 is one of those four functions: there is no static storage
           in which another code pointer could live (K4) and no other address is formed.
        K4 no static storage: .rodata*, .data* and .bss* of usb_kbd.o and of the four unit objects have size 0 (objdump -h); includes of usb_kbd.c: U4's list plus aminds/am_packet.h
           and the four unit headers, naming nothing of U4's forbidden list. am_keymap.o is not in this list: what core 3 may read of it is KB-5.7's alone.
        K5 compile flags: the five K-range objects carry KB-3.10's flags (-fno-lto, -mno-outline-atomics, -fno-jump-tables, -fno-tree-switch-conversion, -fno-tree-loop-distribute-patterns, -fno-optimize-sibling-calls);
           am_keymap.o carries -fno-lto; all read from the build.
        K6 (U5, U7, U8, U9, U11 over the union) no msr/mrs but U5's, no cache maintenance outside the two helpers, no exclusives or LSE, no peripheral address, no uart0_.
        K7 addresses formed: every adrp of the K range lies in usbh_state or usbh_dma (data) or is K3's four .text pages, EXCEPT the one of KB-5.7 (in am_keymap_modifier, into k_modifiers: the K range's only .rodata adrp). HOW THE ADDRESS IS READ (Gate 2 attempt 2, N3): an adrp yields a 4 KiB PAGE, so the check resolves the address as adrp page + the lo12 of the consuming add or ldr within the leaf, and requires it inside [k_modifiers, k_modifiers + 8]; if the compiler forms the adrp against a section anchor of am_keymap.o's .rodata (-fsection-anchors) the resolved address is still k_modifiers' and the rule holds, but the K5 list for am_keymap.c then gains -fno-section-anchors only by a clause he ratifies (KB-19.3); if at -O3 the compiler folds the 8-entry table into immediates and forms NO adrp, the 'exactly one' count fails spuriously and that too is resolved by a flag or a ratified clause, never by an edit of a unit. Both are Gate 3 readings (KB-19.3, record 10.3);
           the cells are reached through a pointer held in usbh_state, as the worker reaches them through its argument.
        K8 stack: U12's bound (4,096 bytes) over the call graph of the union, which the check BUILDS: nodes = functions; edges = direct branches, plus, for each function that holds an indirect transfer (K2), edges to the
           callbacks of ITS literal target set (a table in the check: am_hid_report_feed -> {cb_key, cb_host}; the emit function of am_kbd_state.c -> {cb_emit}; am_packetizer_send -> {cb_tx}; the table is the glue's source read
           once at Gate 3 and pinned by T-KBD's tagging fakes: key and host have the same C type, so the types do not separate them). The graph must be ACYCLIC (a cycle is a K8 failure); the bound is the heaviest path of sub-sp frames
           from usbh_worker_step to a leaf. The nested chain it covers, written out: am_hid_report_feed -> cb_key -> am_kbd_mcu_key -> emit -> cb_emit -> am_packetizer_send -> cb_tx; the cb_host variant (am_kbd_mcu_host);
           the mount, unmount and dead variants (am_kbd_mcu_attached / detached -> emit -> cb_emit -> ...). DEAD's cycle is cut by K1's restriction on usbh_dead: usbh_dead -> usbh_kbd_dead is the only edge between them.
           HK5's painted mark remains the board reading.
        K9 self-test: one planted mutant per rule K1-K8 and per clause of the exception (and the retained U-rule mutants), each failing its named rule and no other, except where the set is named (ADR-0090 A3.1 lists them).
KB-5.4  The units run UNCHANGED: no unit, constant or type is edited (ADR-0034 A2.2 (3)). The units' tests (tests/hal/usbhid/test_am_hid_report.c, test_am_hid_mount.c,
        test_am_keymap.c, test_rp2040_firmware.c) are not edited and keep passing. [REPO]
KB-5.5  Core 3 calls no function of the port, a model, a seam, the menu or the bridge (ADR-0034 A2.2 (2); Roadmap "Out of scope": "core 3 calling the input port's pushes"). Its only
        output toward the guest is the wire. T-K-NAMES (KB-14.1) scans usb_kbd.o's undefined symbols for am_input_, am_disk_, am_machine, kbd_input_. [CONV]
KB-5.6  The tables are the units' argument: am_hid_report_feed receives keymap (kbt.keymap) and a am_hid_host_sink_t whose map is kbt.hostmap, on_host the callback, ctx the glue. [REPO am_hid_report.h]
KB-5.7  THE ONE EXCEPTION (Gate 2 attempt 1, B1; ADR-0090 A3.1 "THE EXCEPTION"). WHAT IS ADMITTED, exactly: (X1) one function of am_keymap.o, am_keymap_modifier, reached on core 3 by the direct call in am_hid_report.o's
        diff_modifiers (K1); it is a LEAF: no bl, no b to another function, no indirect transfer, a frame counted in K8; (X2) one read-only object, am_keymap.c's static const uint8_t k_modifiers[8] (8 bytes, in the .rodata of am_keymap.o),
        read by that function with plain loads through ONE adrp (+ add, or the load's offset) whose RESOLVED address (the adrp's page plus the lo12 of the consuming add or load, within the leaf; an adrp alone gives a 4 KiB page, K7) lies in
        [k_modifiers, k_modifiers + 8] (one past the end allowed); no other adrp of the K range lies in .rodata; and (X3, no store) am_keymap_modifier contains no store of any kind: no instruction whose mnemonic begins with "st" (str*, stp, stur*, stnp, stlr*, stlur*, stxr*, the SIMD st1-st4, whatever the form) and no atomic (the ld<op> family ldadd, ldclr, ldeor, ldset, ldsmax, ldsmin, ldumax, ldumin with their a/l suffixes; cas*; swp*); the check is the mnemonic prefix and the atomic names, not a list of forms (Gate 2 attempt 3, M3, M4; plain ld* loads, ldar and ldxr are loads and are not refused by it). Nothing else
        of am_keymap.o, and nothing of am_hostmap.o, is reachable from either range. WHY IT IS ADMITTED AND NOT REMOVED: the unit calls the function and the units cannot be edited (KB-5.4; ADR-0034 A2.2 (3)).
        WHY IT IS SAFE ON CORE 3, each point a property D4's rules exist to keep: the object is constant BY THE CODE, not by the hardware: it is `static const uint8_t k_modifiers[8]` in am_keymap.c, the only function that names it is am_keymap_modifier, and that function has one memory
        access, one load (am_keymap.c:145-147; no store instruction, checked on the ELF: X3, MK7d), so no instruction of the K range can write it, and no core-0 code writes it either (a const object nothing names but a
        one-load leaf). NOTHING ENFORCES THIS AT RUN TIME: link.ld puts .rodata in a PT_LOAD with FLAGS(4) (:20-34, :78), but the same file says the segments "carry no behaviour; they carry the linker's diagnostic" (:20-28) and mmu.c
        maps flat identity (mmu.c:10), so a store would succeed on either core; the property is the code's, not the MMU's, which is why the ELF check below states it. Reading the object touches no machine state and no other core's state
        and creates no sharing; the image is linked at a fixed address (link.ld:38, 0x80000: no relocation and no position-dependent fix-up at run time), the adrp is the same form every address of the K
        range uses (K3), and core 3 runs with core 0's own MAIR, TCR and TTBR0 with MMU and caches on (smp_entry.S:154-175: g_smp_param's values, cleaned by core 0), so the load is an ordinary cacheable read of the image, the regime in which
        core 3 already fetches its own code; it forms no peripheral address (K6) and no .data or .bss address (K7). THE ELF CHECK THAT PROVES NO OTHER EXCEPTION EXISTS: K1's closed list (the member of am_keymap.o is exactly this one name; the
        function is a leaf), K7 (the K range's .rodata adrps are exactly one, inside am_keymap_modifier, resolving into the symbol k_modifiers, whose size in nm -S is 8), X3, the no-store clause (am_keymap_modifier holds no store instruction: K1 reads the function's instructions, K7's scan sets the rest), K4 (every .rodata*, .data* and .bss* section of usb_kbd.o and of the four unit
        objects has size 0), K2 (no indirect transfer in the function), and -fno-lto on am_keymap.c (K5), so that the two names are the source's and not an LTO clone's. Self-test mutants (ADR-0090 A3.1): MK1c a second am_keymap.o function
        called from the K range ({K1}); MK7b an adrp from am_keymap_modifier to another .rodata object ({K7}); MK7c a second function of the K range forming an adrp into k_modifiers ({K7}); MK7d a store instruction planted in am_keymap_modifier ({X3}, the no-store clause, which has its own check id: Gate 2 attempt 3, M3). THE ALTERNATIVE WEIGHED AND REJECTED: core 0 builds
        the 8-byte table too, like the two 256-byte ones (.rodata would be 0 everywhere and no exception would exist). It does not remove the dependency: the unit calls am_keymap_modifier by name, so a table in the cell needs a SECOND
        definition of that function on core 3 (a function of usb_kbd.o not named usbh_kbd_*, with a body the RP2040 does not run) and the real one renamed out of am_keymap.o by a -D on its compile line (a duplicate symbol otherwise): three build
        and naming exceptions to avoid one, and the code core 3 runs for the unit's call would no longer be the unit's. The named exception is the smaller correct change and keeps the six units unedited. D4's "no .rodata on core 3"
        gains this one named 8-byte read-only exception (ADR-0093, Consequences); if he refuses it the release returns to Gate 1 with the alternative he names. [CONV; REPO]


6. THE VIRTUAL KEYBOARD MCU: THE GLUE (usb_kbd.c)
--------------------------------------------------

KB-6.1  State (inside usbh_state): am_hid_report_t rep; am_hid_mount_t mnt; am_kbd_mcu_t mcu; am_packetizer_t pk; uint8_t stage[128]; uint32_t stage_n, stage_fr; uint8_t stage_over; uint8_t led_want;
        struct { uint8_t on; uint8_t sent; } led; uint8_t enabled; am_hid_key_fn key_fn; am_hid_host_sink_t hostsink (map, on_host, ctx); uint32_t kb_wr (the producer's copy of wr, KB-4.6); the pointers to kbt and the cells. [CONV]
KB-6.2  usbh_kbd_init, called once by core 3 after it reads ctl.start == 1 and before its first poll: checks kbt.magic (KB-4.5); am_hid_report_init, am_hid_mount_init,
        am_kbd_mcu_init(&mcu, usbh_kbd_cb_emit, glue), am_packetizer_init(&pk, usbh_kbd_cb_tx, glue); key_fn = usbh_kbd_cb_key; hostsink = { kbt.hostmap, usbh_kbd_cb_host, glue } (so that the four addresses are formed HERE and nowhere else, K3: report
        calls only load them); stage_n = 0; stage_over = 0; led.on = 0; led.sent = 0 ("the LED is dark at power-up", G0 K8 [AHRM
        node0177: "the Caps Lock LED is shut off" at the end of start-up]). The packetizer's first SEQ is its own (am_packetizer_t.seq); the bridge takes the first packet without a gap
        check (am_input_bridge.c:90 have_seq). [REPO]
KB-6.3  MOUNT. A pipe is a KEYBOARD PIPE when it is the first interrupt-IN pipe of a HID interface (a usbh_pipe_t with dci != 0 and hid != 0) with cls[0] == 3, cls[1] == 1, cls[2] == 1, the glue is enabled, and SET_PROTOCOL(boot)
        for it completed with CC_SUCCESS (section 7); the pipe record's kbd flag is then 1. At E16, BEFORE the pipes are armed, usbh_enum_e16 calls usbh_kbd_mount(ws, pi) for each keyboard
        pipe. mount: if am_hid_mount_add(&mnt, ws, pi) returns true (the first keyboard interface): am_hid_report_init(&rep); am_kbd_mcu_attached(&mcu) (STATUS attached, once); publish the
        staged frame (KB-6.6). It then sets led_want from mcu.caps_locked and queues the LED job (KB-8.2). A second interface's add returns false: no frame. [REPO am_hid_mount.c; RP2040 main.c:
        307-358's order: add, report_init, attached; CONV: before the first arm, so STATUS attached is the first frame of the stream]
KB-6.4  REPORT. In usbh_pipe_event, for a completion CC_SUCCESS or CC_SHORT on a pipe with kbd == 1, AFTER the existing count, length and civac of the report buffer (usb_enum.c:188-194) and
        BEFORE the pipe's re-arm: usbh_kbd_report(ws, pi, len): (a) len != 8 -> kb_short++ and nothing else; (b) the 8 bytes are copied into a private array on the stack (the controller's
        buffer is never read by a unit, and the order "copy, then re-arm" is a rule: the re-armed TD reuses the buffer, G0 HK-F20); (c) am_hid_mount_has(&mnt, ws, pi) false -> counted and
        dropped; (d) kb_rep++; am_hid_report_feed(&rep, copy, 8, keymap, key_fn, glue, &hostsink) with key_fn and hostsink the values stored at init (KB-6.2): no function address is formed here (K3); (e) the LED check (KB-8.2); (f) publish (KB-6.6); (g) the arm decision (KB-6.9). [CONV; REPO]
KB-6.5  Callbacks. cb_key(ctx, code, down): am_kbd_mcu_key(&mcu, code, down); kb_edge++. cb_host(ctx, fn, down): am_kbd_mcu_host(&mcu, fn, down); kb_edge++. cb_emit(ctx, out): am_packetizer_send(&pk,
        out). cb_tx(ctx, byte): append to stage[] (128 bytes; one report's group is at most 100 bytes, KB-6.7; mount, unmount and dead are their own calls and stage at most a 5-byte STATUS, so a byte beyond the array is impossible);
        a byte that would fall beyond the array is NOT stored: it sets stage_over and does nothing else (a callback never calls the worker: K1, K8). Frames are counted when a 5th byte completes: stage_fr++.
        THE STAGE GUARD (a runtime guard, as D4's is; the case cannot arise for any report, legal or not: KB-6.7's counts use only the units' structure): the extern entry point that ran the units tests stage_over at its end, BEFORE publication: if set, the stage is
        RESET FIRST (stage_n = 0, stage_fr = 0, stage_over = 0, am_hid_report_init(&rep)); then, in usbh_kbd_mount, usbh_kbd_unmount and usbh_kbd_report only, one note (what=kbstage, n = the stage_n the overrun reached) and
        usbh_dead(USBH_WHY_KBD) (the DEAD why "kbd", appended to the why list). usbh_kbd_dead, which usbh_dead itself calls (KB-9.5), only discards an overrun group and never calls usbh_dead, and it unmounts through a static helper that carries no guard (the guard sits in the extern entry points only: K1; K8's
        acyclicity), so DEAD's own call of the glue re-enters it with an EMPTY stage and no path leads back to usbh_dead. [CONV]
KB-6.6  PUBLICATION. At the end of each call that can stage frames (mount, unmount, report, dead), the staged group is published as ONE unit: free = 512 - (wr - ldar rd); if stage_n <= free: the
        bytes are stored to data[(wr + i) & 511], then stlr wr; kb_fr += stage_fr; else the whole group is DROPPED: kb_drop += stage_fr, and (reason below) am_hid_report_init(&rep). stage_n = 0.
        Reason for the group rule: a frame cut off the middle of a report is worse than a whole report lost (the SEQ values the packetizer already spent make the loss a GAP, which the
        bridge answers with a release-all, am_input_bridge.c:90-100, "today's documented answer to a lost packet"). Reason for am_hid_report_init after a drop: the unit's previous report would
        otherwise still list keys the guest has just been told were released; with have_previous false the next report MAKEs every key still held, after the gap's release-all. [CONV, INF]
        Consequence, stated: a drop that carries a Caps Lock edge leaves the unit's lock and the guest's lock different (release_all BREAKs $62 if held, am_input_bridge.c:65-76); the drop is
        a defect path, expected at 0 (KB-6.8, KB-13.5 I4), and not repaired. The same holds for the group that carries STATUS detached (an unmount, a disarm, DEAD): it is the one group a drop is not expected for while the pipe is ARMED (one frame of 5
        bytes against a ring that the arm test keeps at least 100 bytes free while a keyboard pipe is armed); for a HELD pipe (KB-6.9: free < 100, no TD outstanding) the ring can be nearly full when the keyboard is removed (the window is the few ms in which core 0 drains 16 bytes a call), and the group may then be dropped; if the ring is full anyway the group is dropped, keys stay down with no frame ever sent, kb_drop counts it, I4 shows it
        and the reader FAILs on kb_drop > 0 (KB-17.3).
KB-6.7  Worst frames per report: at most 6 key releases (step 1) + 7 modifier edges (steps 2-3: the two Ctrl bits fold into ONE Amiga Ctrl, so the eight HID modifier bits give at most 7 distinct edges, and a bit is either
        released or pressed in one report, never both; am_hid_report.c:90-117, bit_is_plain_modifier) + 6 key presses (step 4) = 19 frames, plus at most ONE RESET = 20 frames = 100 bytes. One RESET and not two: am_kbd_mcu_key emits
        RESET only on a qualifier PRESS that completes the combo while reset_sent is false, and reset_sent is cleared only by a qualifier RELEASE (am_kbd_state.c:52-66); am_hid_report_feed's four steps put every release (steps 1-2)
        before every press (steps 3-4), and the ErrorRollOver branch does the same (releases, then presses), so after the first completion no release can follow in the same report to re-arm it [INF from am_hid_report.c:145-200
        and am_kbd_state.c:52-66]. The worst case T-KBD runs: the Application key (HID 0x65, mapped to Right Amiga as a KEY, am_keymap.c:90) released in step 1 re-arms the combo and the RGUI modifier pressed in step 3 completes it:
        one RESET. (Gate 2 attempt 1 read "7 modifier edges, up to 2 RESETs, total 105": the 7 is right and corrects the draft's 8; the second RESET is not reachable, so the total is 100 and not 105: docs/gate1_record.md section 9, C13 (b).)
        The F12 HOST frame replaces a key frame (a usage with no keymap entry gives no key frame). The stage is 128 bytes (>= 100 + a 5-byte STATUS in the same call: never occurs, mount and unmount are their own calls).
KB-6.8  Backpressure is the rule, the drop the counted last resort: a keyboard pipe is armed only when free >= 100 bytes (KB-6.9). With ONE keyboard interface armed, the ring therefore
        holds the next report when it completes and kb_drop stays 0; with two interfaces armed (R-USB-KBD-MULTI) the guarantee is not joint and a drop is possible. [CONV]
KB-6.9  The arm decision. A keyboard pipe (kbd == 1) is armed at THREE places of the code, and the room test applies at each: (1) the FIRST arm at E16 (usbh_enum_e16 arms every pipe in a loop, usb_enum.c:923-932; for a pipe
        with kbd == 1 the loop asks usbh_kbd_arm_ok(ws, pi) first); (2) the re-arm after a report ((g) of KB-6.4) and the CC_MISSED re-arm (usb_enum.c:210-212, "counted only, no halt": the same test); (3) the arm after J_EPRESET
        (KB-9.7). The test: if free >= 100 the pipe is armed (usbh_pipe_arm); else the pipe record's held flag is set, kb_hold++ (once per hold episode), and the pipe is NOT armed. usbh_worker_step calls usbh_kbd_hold_poll each
        step: for each held pipe, if free >= 100, held := 0 and usbh_pipe_arm. A held pipe has no TD outstanding (armed == 0 in usbh_pipe_t's words): the device NAKs and keeps its report [xHCI: no TD queued, no transaction; G0 findings
        A2, HK1-adjacent: read at S3a only if it ever happens, KB-17 F7]. Removal, disarm and J_EPRESET clear held. [CONV]
KB-6.10 Reports of interfaces that are not keyboard pipes are counted and re-armed exactly as P3 shipped: no code of usbh_pipe_event changes for them. [T-ID of the USB-host-only image]
KB-6.11 Two keyboard interfaces share one am_hid_report_t, one mount table and one MCU (as the RP2040's single g_hid, g_mount, g_mcu): STATUS attached at the first mount only, detached at
        the last unmount only; reports of two keyboards interleave their diffs and give spurious edges. PRE-EXISTING, shown by a host test, registered (R-USB-KBD-MULTI), not fixed. [REPO
        firmware/rp2040/src/main.c:40-41; am_hid_mount.c's comment]
KB-6.12 ErrorRollOver, the Ctrl fold, the qualifier order, the rollover rule, the first-report rule (a MAKE for every key held after a mount, have_previous false) and the unmapped-position
        rule are the unit's, unchanged, and are not re-tested by this release beyond one integration case each in T-KBD. [REPO am_hid_report.c]
KB-6.13 The glue sends no frame but through the packetizer; it never writes a byte of the wire except in KB-6.6's publication. [CONV]


7. THE CLASS REQUESTS AND THE CONTROL ENCODERS (THE OUT DATA STAGE)
-------------------------------------------------------------------

KB-7.1  Which interfaces and when. After E14 (SET_CONFIGURATION) and E15 (the report descriptors), and BEFORE E16 arms any pipe, for each pipe that the E16 loop would arm (usbh_pipe_t with dci != 0 and hid != 0) with cls == {3, 1, 1} the enumeration job
        sends, in this order, step E17 SET_IDLE then step E18 SET_PROTOCOL(boot), on that interface; then E16 as today. Reason for the place: a pipe is armed only after its protocol is
        set, so the first report is a boot report; the Competition Pro's report-descriptor path (E15, U7) is not touched, because E17-E18 are per keyboard interface only. The order
        idle-then-protocol is not stated by the specification (H7 asks only for a Set_Protocol after configuring); it is TinyUSB's [EXT] and nothing depends on it [CONV]. [HID 7.2.4, 7.2.6; F.4, F.5 p.85]
KB-7.2  SET_IDLE: bmRequestType 0x21, bRequest 0x0A, wValue 0x0000 (duration 0 in the high byte: indefinite; report ID 0 in the low byte: all reports), wIndex = the interface number,
        wLength 0. [PRIMARY HID 7.2.4 p.62-63 (H2); the duration is a CONV: 0, reasons below]
KB-7.3  SET_PROTOCOL: 0x21, 0x0B, wValue 0 (boot protocol), wIndex = the interface, wLength 0. [PRIMARY HID 7.2.6 p.64 (H1), F.5 p.85 (H7)]
KB-7.4  Why SET_IDLE(0) and not the device default (HID 7.2.4 p.63: "The recommended default idle rate (rate when the device is initialized) is 500 milliseconds for keyboards (delay before first repeat rate)") [CONV, B-i checked;
        DECISION of this redraft for his ratification, Gate 2 attempt 1's list item 3]: the upper byte of wValue 0 means the endpoint reports ONLY ON A CHANGE (HID 7.2.4 p.62-63: "When the upper byte of wValue is 0 (zero),
        the duration is indefinite. The endpoint will inhibit reporting forever, only reporting when a change is detected in the report data" [PRIMARY]), which is exactly what the unit consumes: am_hid_report_feed diffs every
        report against the previous one, so a periodic duplicate carries no information, and the unit never repeats a key (am_kbd_state.c emits one MAKE per press and one BREAK per release and has no timer [REPO]). HID gives
        typematic to the host (F.4 p.85: "The system shall implement typematic repeat rate and delay"; the 500 ms default is "the delay before first repeat"); what the guest does with a key held down is the guest's own
        behaviour and no statement of this text depends on it. (Revisions 1-2 said "the Amiga's input.device repeats from the MAKE code, AHRM node0199 K13": DELETED, Gate 2 attempt 1 B2: node0199 says only that keycodes carry
        down and up transitions, up = down + $80, and that raw keycodes are positional; it carries no word on repeat, and no other source on the Amiga's repeat was read.) Today's path sets 0 [EXT, G0 2.6; not the basis]; fewer
        periodic split transactions through the single TT. Cost: a report lost between the controller and the unit would not be repaired by a duplicate within 500 ms; against it: the controller retries a failed interrupt
        transaction itself, every loss path of the ring is counted (I1-I5), and S2b's 138 reports in 495 s on his receiver show that this receiver does not repeat at 500 ms on its own [INF, HK4]. If HK4 reads a stuck key with
        I1-I5 holding, a corrective release restores the default (the wValue's high byte, KB-7.2) and no other statement moves.
KB-7.5  E17 (SET_IDLE). SET_IDLE is not required of the host: HID 7.2 (PDF p.61, printed 51) marks as required only Get_Report ("mandatory and must be supported by all devices") and, "only for boot devices", Get_Protocol and
        Set_Protocol; Set_Idle carries no footnote; F.4 (p.85) lists Set_Protocol among what a non-USB-aware system shall do and names Set_Idle only as an OPTION for typematic timing ("may use ... the Set_Idle request"); F.3
        (p.84) says the Boot Keyboard shall SUPPORT Set_Idle, a duty of the device [PRIMARY]. DECISION (for his ratification, Gate 2 attempt 1's list item 2): a failure of E17 never costs the keyboard. A STALL is logged (kb_idle_stall), not
        retried, not an abandon, not a disarm, and the interface is still driven; it is TOLERATED, as the answer of a nonconforming device (F.3 says a boot keyboard shall support Set_Idle), not "a valid answer" (revisions 1-2
        cited USB 2.0 9.2.7 for that wording). Any other completion code (a timeout, a transaction error) takes usbh_ctl_result_retry's rule ONCE (one retry, with the err record of step 17); after the retry fails, E17 is
        logged (kb_idle_fail) and the enumeration CONTINUES to E18 with the interface still a candidate keyboard pipe. If the device is truly unresponsive, E18 fails by its own rule and abandons it there; if only SET_IDLE failed,
        the keyboard is kept. Reason: the unit's correctness does not depend on idle 0 (KB-7.4: the diff makes a duplicate invisible), and a timeout on an optional request must not spend the keyboard and the sitting.
        E18 (SET_PROTOCOL). A STALL means the interface is NOT driven as a boot keyboard (H6: the boot keyboard shall support Set_Protocol): logged (kb_prot_stall) with a HID record (USBH_HID_SKIP) and the note what=kbdproto;
        kbd stays 0; the interface's reports are counted (xfer) and not decoded; the device is kept. A STALL is handled BEFORE usbh_ctl_result_retry is consulted, as E15 does (usb_enum.c, EN_E15: "o->code != CC_STALL"),
        because that function returns -1 (abandon) for a STALL [REPO usb_enum.c:usbh_ctl_result_retry]. Any other completion code on E18 takes that function's existing rule (one retry, then abandon of the device) with the err
        record's step 18. Behind a TT a transaction error is reflected as a STALL status (USB 2.0 11.17.1, as ADR-0090 A2.1 rule 2 reads it), so a STALL on E17 or E18 behind the TT is not separable from the device's own answer:
        both are taken as the device's answer, and HK1 reads what happens on the receiver. The 1 s wait for a disconnect is E15's alone (U7) and is NOT taken for E17-E18. [CONV]
KB-7.6  Control OUT with a data stage, the one new mechanism of P4 (G0 G3). Today's encoders cannot send it: usbh_trb_setup writes TRT IN whenever wLength != 0 (usb_xhci.c:150-156),
        usbh_trb_data writes DIR IN unconditionally (:158-164), usbh_ctl_begin cleans nothing before its doorbell and civac's only the IN buffer (usb_enum.c:105-137) [REPO]. The existing
        functions and their frozen literal tests (T-ENC-U) are NOT changed; two functions and one begin are added (Smallest Correct Change), and the direction inference of usbh_enum_xfer_event is corrected under the macro (below):
          usbh_trb_setup_out(t, bmrt, breq, wval, widx, wlen, cyc): as usbh_trb_setup except the Transfer Type field is 2 (OUT Data Stage) when wlen != 0 and 0 when wlen == 0;
          usbh_trb_data_imm(t, data8, len, cyc): the immediate-data Data Stage TRB, DIR 0 (OUT), IDT 1, Length len (1..8), TD Size 0, no ISP, no IOC, no chain;
          usbh_ctl_begin_out(i, ws, bmrt, breq, wval, widx, data8, wlen): Setup (usbh_trb_setup_out), Data (usbh_trb_data_imm), Status (usbh_trb_status(t, 0, cyc): DIR IN, IOC), one TD set on
          the slot's EP0 ring, one doorbell, no buffer, no civac (the data is in the TRB, which the ring commit cleans like every TRB, ADR-0090 D6.2); the op's fields are set so that the existing completion code is right
          for an OUT data stage: o->setup_pa, o->data_pa and o->status_pa, set from usbh_ring_put exactly as usbh_ctl_begin sets them (usb_enum.c:127-134; the fail_dir test compares the failing TRB's address with data_pa and status_pa, usb_enum.c:252, so a begin_out leaving data_pa 0 would send every data-stage failure down the 'else 0' arm), o->wlen = 0 (no IN buffer, so the success branch's civac of wlen bytes, usb_enum.c:243-245, does not run), o->has_data = 1, o->dout = 1 (dout is the op record's reserved byte rsv0, named under the macro,
          stored 0 by usbh_ctl_begin and 1 here); the deadline is usbh_ctl_bound_ms(d->is_hub, wlen, d->mps0) as for a one-packet data stage (a bound, not a prediction).
        THE DIRECTION INFERENCE (Gate 2 attempt 1, C4). For a failing TRB usbh_enum_xfer_event sets o->fail_dir, "the direction of the stage whose transaction failed" (usb_host.h:392), and usbh_enum_cce hands it to Clear_TT_Buffer's
        wValue bit 15 (usb_enum.c:160-163; usbh_ctt_wvalue, usb_xhci.c:225-228) when the device sits behind a TT, which the keyboard does (the internal hub's TT). Today's line (usb_enum.c:252): data TRB -> 1 (IN), status TRB ->
        (has_data ? 0 : 1), else 0, assumes the data stage is IN. For SET_REPORT the data stage is OUT and the Status stage IN, so BOTH values would be inverted and the Clear_TT_Buffer of a failing LED request would name the wrong
        direction. USB 2.0 Table 11-18 (wValue of Clear_TT_Buffer, PDF p.452, printed 424): bit 15 "Direction, 1 = IN, 0 = OUT", with the endpoint number, device address and type "of the full-/low-speed endpoint (as specified in the
        corresponding split transaction)" (11.24.2.3) [PRIMARY for what bit 15 is]; 11.17.5: a failed bulk/control split leaves the TT buffer busy and "as part of endpoint halt processing ... the host software must use the Clear_TT_Buffer request" [PRIMARY].
        WHAT THE SOURCE DOES NOT SAY (Gate 2 attempt 2, N4a): for a CONTROL endpoint, whether bit 15 names the failed stage's direction or the transfer's data direction; 11.24.2.3 says only that the address, number and type are 'as specified in
        the corresponding split transaction'. The per-stage reading below is [INF, inherited from R0568's ratified usb_enum.c:252], the more natural reading of 'the corresponding split transaction'; a wrong direction costs a no-op by
        11.24.2.3's own last sentence (clearing a non-buffered transaction is 'a functional no-operation'), and the LED it serves is cosmetic.
        THE CORRECT BEHAVIOUR, specified: fail_dir = the direction of the stage that failed: Setup stage 0 (OUT); Data stage: IN (1) when dout == 0, OUT (0) when dout == 1; Status stage: opposite to the data stage, IN (1) when there is no data
        stage or the data stage is OUT, OUT (0) when the data stage is IN. I.e. data TRB -> (dout ? 0 : 1); status TRB -> (has_data ? dout : 1); else 0. With dout == 0, which every frozen op has, the values are today's, so the edit
        under the macro changes nothing for an IN op (T-ENUM's goldens unchanged; T-KBD adds the OUT cases). The RECOVERY PATH of a failing OUT request is the xfer op's own: for a halting code Reset Endpoint (X_RESETEP), Clear_TT_Buffer to the
        parent hub's TT with fail_dir (X_CTT), Set TR Dequeue (X_SETDQ); otherwise Stop Endpoint (X_STOP) then Set TR Dequeue (usb_enum.c, usbh_enum_cce, usbh_enum_xfer_event, usbh_enum_timers) [REPO]. The statement of revisions 1-2
        "no new recovery code" is WITHDRAWN as unspecific (and J_HUBCHG's path, which it named as the precedent, is not this path): no recovery code is added, but the path's input fail_dir is corrected as above.
        [PRIMARY xHCI Table 4-7 p.193 (host-to-device, wLength > 0: Setup TRT OUT Data Stage, Data Stage DIR OUT, Status Stage DIR IN); Table 6-26 (Setup Stage TRB) p.431 for its bits 0-8 and p.432 for the Transfer Type field,
        bits 17:16 (0 no data, 2 OUT, 3 IN); 6.4.1.2.2 p.432-434, Tables 6-27 to 6-29 (Data Stage TRB: IDT bit 6 "contains data, not a pointer", Length "between 1 and 8", "the only Transfer TRB of the TD", DIR bit 16 cleared =
        OUT, Transfer Length 16:0, TD Size 21:17)]
KB-7.7  The literals (the spec's hand-derived values, against which T-ENC-K checks the encoders; cyc is the cycle bit; TRB_TYPE_SHIFT 10, T_SETUP 2, T_DATA 3, T_STATUS 4, TRB_IDT 0x40,
        TRB_IOC 0x20, TRB_DIR_IN 0x10000, TRT shift 16 [REPO usb_host.h:157-175]):
          SET_IDLE(0), interface 0:      Setup  dw0 0x00000A21  dw1 0x00000000  dw2 0x00000008  dw3 0x00000840|cyc
          SET_PROTOCOL(boot), interface 0: Setup dw0 0x00000B21  dw1 0x00000000  dw2 0x00000008  dw3 0x00000840|cyc          (wLength 0: TRT 0, no Data stage)
                                         Status dw0 0 dw1 0 dw2 0 dw3 0x00011020|cyc            (IOC, TRB type 4, DIR IN)
          SET_REPORT(Output, 0x02), interface 0: Setup dw0 0x02000921  dw1 0x00010000  dw2 0x00000008  dw3 0x00020840|cyc   (TRT 2)
                                         Data   dw0 0x00000002  dw1 0x00000000  dw2 0x00000001  dw3 0x00000C40|cyc            (IDT, type 3, DIR 0, length 1, TD size 0)
                                         Status dw0 0 dw1 0 dw2 0 dw3 0x00011020|cyc
          SET_REPORT(Output, 0x00): as above with Data dw0 0x00000000. wIndex = the interface number in dw1's low half (interface n: dw1 |= n).
        The values come from: dw0 = bmRequestType | bRequest << 8 | wValue << 16; dw1 = wIndex | wLength << 16; dw2 = 8; dw3 = cycle | IDT | type << 10 | TRT << 16 (Table 6-26) [INF, arithmetic;
        the field positions: PRIMARY Tables 6-26 to 6-29]. T-ENC-K recomputes none of them from the encoders' own constants for the comparison: the literals are typed in the test.
KB-7.8  usb_host.h gains: RT_H2D_CLS_IF 0x21 (class, interface, host to device: D6..5 = 1, D4..0 = 1, USB 2.0 Table 9-2 p.276 [PRIMARY]); RQ_SET_REPORT 9, RQ_SET_IDLE 0x0A, RQ_SET_PROTOCOL 0x0B
        (HID 7.2.2, 7.2.4, 7.2.6 [PRIMARY]); TRB_TRT_OUT 2. The first-order check: RQ_SET_CONFIGURATION is also 9 (a different request type; no confusion in the tables of T-ENC-K).
KB-7.9  The step numbers: E17 = SET_IDLE, E18 = SET_PROTOCOL, E19 = SET_REPORT (the LED), as the err records' step field (E<n> = n). [CONV: E16 is the arming]
KB-7.10 H3 (HID 7.2.2): wValue = report type in the high byte (2 = Output), report ID in the low byte (0, the boot descriptor has no Report ID); wLength = report length (1). [PRIMARY HID 7.2.1
        p.61, 7.2.2 p.62; INF for the Report-ID-0 reading, G0 H3]. HID does not say what a boot keyboard does with a Set_Report whose wLength is not 1 (G0 2.5): P4 sends only 1.


8. THE CAPS LOCK LED
---------------------

KB-8.1  The lock is am_kbd_mcu_t.caps_locked on core 3: the virtual MCU owns it as the RP2040 does [AHRM node0175 K6; ADR-0034 A2.2 (3), "under D only, its LED, lit by SET_REPORT(Output)"; Q8 a].
        The AHRM documents no host-to-keyboard LED command (G0 1.4); the LED is a host-facing function of the virtual MCU, the guest sees nothing new.
KB-8.2  After each report's feed (not each edge), and at mount, if mcu.caps_locked != led_want then led_want := mcu.caps_locked and, for every mounted keyboard interface that has no J_KBDLED
        queued or running (usbh_job_queued(J_KBDLED, ws, pi)), usbh_job_push(J_KBDLED, ws, pi, 0). The job reads led_want WHEN IT STARTS, so an LED change while a request is in flight
        coalesces (the last wins) by construction. [CONV]
KB-8.3  The request: SET_REPORT, 0x21, 0x09, wValue 0x0200, wIndex = the interface, wLength 1, data one byte: 0x02 (Caps Lock on) or 0x00 (off); Num Lock, Scroll Lock, Compose, Kana and the
        constant bits 5-7 are 0 (the output items are absolute: "the state of each LED must be included in output reports (0 = off, 1 = on)"). [PRIMARY HID App. B p.69-70 (H4), 7.2.2 (H3);
        App. C p.72 (H5): LED states are set by the host with an absolute report; F.3 p.84: the boot keyboard does not maintain LED states without it]. Sent through usbh_ctl_begin_out (KB-7.6),
        step E19.
KB-8.4  The LED is also sent once at every mount (after the class requests and the arming, as the job queued by KB-6.3), with the unit's CURRENT lock: a replugged keyboard starts dark (G0 K8
        [AHRM node0177]) and the unit's lock persists across a detach (am_kbd_state.c clears it only in am_kbd_mcu_init and toggles it only at a Caps press). [CONV; REPO]
KB-8.5  A STALL, a transaction error, a timeout or a halted EP0 on the request is logged ONCE and NOT retried (the LED is cosmetic and host-facing; the guest sees nothing, Q8 a): kb_led_stall or
        kb_led_fail, one note record (what=led: n = the completion code, byte = the byte sent, if = the interface; KB-13.1). The keyboard's interrupt pipes are not disarmed by an EP0 error on the LED. The control endpoint's recovery
        is the xfer op's, as KB-7.6 specifies it, with the corrected fail_dir: (a) a halting code takes Reset Endpoint, Clear_TT_Buffer to the parent hub's TT with the direction of the failed stage (Table 11-18), Set TR Dequeue; any
        other failure takes Stop Endpoint and Set TR Dequeue; (b) T-KBD's fake models the TT's Clear_TT_Buffer and asserts its direction bit on a failing SET_REPORT, data stage and status stage (F40); (c) T-KBD asserts the pipes
        keep re-arming after a failed LED request. [CONV; REPO]
KB-8.6  A device removed while the request is in flight is handled by the removal path first; the job purge (usb_worker.c:121-146, ws match) gains J_KBDLED beside J_HUBCHG and J_EPRESET, so no
        op is left pending on a freed slot. [REPO usb_worker.c:129-130; G0 F12]
KB-8.7  Whether the LED lights is a property of the keyboard and, for a wireless one, of its receiver; the log cannot separate "acknowledged and lit" from "acknowledged and ignored"
        (G0 2.5, R-USB-KBD-LEDDEV). His answer "il LED segue si/no" decides (KB-17).
KB-8.8  While the F12 menu is open the lock keeps moving on core 3 and the LED follows it; at close the guest's lock is pushed to agree with the MCU's (ADR-0086 D2.6, restated by A4): the LED
        and the guest's lock agree again at the close. [ADR-0086 A4.3]


9. HOT-PLUG, REMOVAL, DEAD
---------------------------

KB-9.1  UNMOUNT. usbh_kbd_unmount(ws, pi) is called for each keyboard pipe at the point where the removal path has stopped the slot's endpoints and before the slot is freed (J_REMOVE, usb_enum.c
        usbh_job_to_remove and the J_REMOVE order, SPEC 6.10; children first, deepest first, ADR-0090 D12.4). If am_hid_mount_remove(&mnt, ws, pi) returns true (the last keyboard interface):
        am_hid_report_init(&rep); am_kbd_mcu_detached(&mcu) -> STATUS detached; publish. The bridge's release_all then BREAKs every code it holds and sets present false (am_input_bridge.c:65-76,
        the STATUS case in process()), so a keyboard removal cannot leave a stuck key (packet contract section 3). kbd and held are cleared; the pipe is not re-armed. [REPO; CONV for the place]
KB-9.2  A Transfer Event that arrives for a gone slot after the removal is counted (stat.late) and dropped (ADR-0090 D12.4); no report is fed after the unmount (am_hid_mount_has false). [REPO]
KB-9.3  A keyboard pipe DISARMED by the controller-error path (USBH_ACT_DISARM, the pipe reset limit of SPEC 6.11) while the device stays enumerated: usbh_kbd_unmount for that pipe (the keyboard
        is, from then on, functionally gone), so keys do not stay down. A disarm is permanent for the device's life as P3 ships it. [CONV]
KB-9.4  Rule 1 (ADR-0090 A2.1: a connection change on a live child whose port is no longer enabled is a detach then an attach) takes this same path: unmount, then a fresh enumeration, then mount
        again: STATUS detached, STATUS attached, the LED re-sent. [REPO]
KB-9.5  DEAD (usbh_dead, usb_worker.c:84-94): before the worker idles for ever, usbh_kbd_dead() unmounts every mounted keyboard pipe (best effort: a frame is published if the ring has room, KB-6.6)
        so that keys do not stick while "the machine keeps running and only input is lost" (Roadmap, "Core 3"). THE ORDER INSIDE usbh_dead (Gate 2 attempt 3, M2): after S.phase = USB_ST_DEAD and S.dead_why are set and usbh_xhci_dead_rs() has run, usbh_dead calls usbh_kbd_dead() BEFORE its own usbh_publish() (usb_worker.c:84-93 publishes last; the edit inserts the call above that line), so that the one DEAD snapshot contains the unmount frame's counts (kb_fr, kb_wr, kb_unmount): were the call placed after the publish, no later publication would ever exist (the worker idles for ever), the snapshot's kb_wr would stay one frame behind wr and I1c (KB-13.5) would read FAIL on every DEAD log whose DEAD is the expected outcome. The reverse order is therefore not admitted; Gate 3 reads it on the source and in T-KBD's DEAD case. usbh_dead's call of usbh_kbd_dead re-enters the glue while a stage may hold an overrun group: the guard of KB-6.5 has
        reset the stage first, usbh_kbd_dead discards an overrun group and never calls usbh_dead, and the guard cannot occur for any legal report (KB-6.7's bound). A core 3 that hangs WITHOUT reaching DEAD writes nothing: keys held at that instant stay
        down in the guest (R-USB-KBD-STALL, registered, not fixable from core 0 without a second writer on the wire). [CONV]
KB-9.6  A keyboard replugged: STATUS attached clears the bridge's held set (process()'s STATUS case), the unit's previous report is reset (am_hid_report_init at the first mount), the MCU's lock persists and the LED
        is re-sent (KB-8.4). [REPO]
KB-9.7  J_EPRESET of a keyboard pipe (a halted endpoint) is unchanged: after the reset the pipe is re-armed under KB-6.9's rule; the unit keeps its state. [REPO usb_enum.c:204-216]


10. CORE 0: THE TABLES, THE DRAIN, THE STATUS LINE
--------------------------------------------------

KB-10.1 THE TABLES. On the success path of usb_boot_run, after ctl is filled and BEFORE B8's store-release of ctl.start = 1 (usb_boot.c:1069-1074 at 309cece5), core 0 builds the two 256-byte
        tables into kbt with am_keymap_build(kbt.keymap, AM_KEYMAP_ISO) and am_hostmap_build(kbt.hostmap) (the RP2040's form factor and constants, firmware/rp2040/src/main.c:74, 506-507: "flip to
        AM_KEYMAP_ANSI here if the attached USB keyboard is ANSI"), stores kbt.form, then stlr kbt.magic (KB-4.5). They run once, on core 0, may use memset and the const tables, and are nowhere
        near core 3 (the reason G0 4.2 (i) chose this design: it keeps U4's .rodata == 0 in the worker's objects). On a FAIL path (start = 2) no table is built. No new boot marker is added (the
        status field's " kb:" is the witness). Which form factor his keyboard is: INFORMATIONAL, NOT A DECISION (the question check of D5, docs/gate1/question_check_d5.txt: no answer changes the table, this text, the ADR or the image; the sitting sheet asks him to write "ISO" or
        "ANSI" for the register, and if ISO to press the two keys as information, never as a condition). The ISO constant stands; it loses no key that an ANSI keyboard can send: the ISO table is a strict superset of the ANSI
        one (two more entries, no collision), and HUT 1.7's footnotes show why the superset is the safe one: usage 0x32 "Non-US #" lists a US mapping (footnote 5, "US: \|"), so an ANSI keyboard may send 0x32 for its backslash, and 0x64 is the
        102nd key, "typically near the Left-Shift key in AT-102 implementations" (footnotes 9, 10) [PRIMARY HUT 1.7, hut1_7.pdf.txt:3078, 3083-3085, as the question check read them]. What the choice changes is
        exactly two usages: AM_KEYMAP_ISO adds HID 0x32 -> Amiga $2B and HID 0x64 -> Amiga $30 to the common table (src/hal/usbhid/am_keymap.c:113-116 (k_iso_only) and :130-135; no other entry differs), and
        the AHRM says the international keyboards "have two more keys that are 'cut out' of larger keys on the USA version ... $30, cut out from the left shift, and $2B, cut out from the return key"
        (node019A, 8 / Type of Data Received / RAW Keycodes 00-3F) [AHRM, REPO]. [CONV; REPO]
KB-10.2 THE DRAIN. kbd_input_poll, under AM_CORES_USB_KBD, replaces its UART loop by: w = ldar kbw.wr; r = kbr.rd (core 0's own word, plain load); n = w - r; if n > 16, n = 16; for each of the n
        bytes: am_input_bridge_byte(&g_bridge, kbw.data[(r + i) & 511]); then stlr kbr.rd = r + n; wire_rd += n. The loop is inline in kbd_input_poll (no new function: the component-observation
        groups and the call sites keep their names); the menu's host-group step (am_disk_menu_host_step) follows as today (kbd_input.c:219-224). [CONV: 16 = the PL011 FIFO's depth, so the worst
        cost per call equals today's, G0 4.3; the remainder waits for the next call: 28,300 calls a second (main.c:3159-3172) against a few hundred bytes a second at most]
KB-10.3 Nothing else of core 0 changes: ks_drain (audio first: "ORDER IS NORMATIVE"), hal_wait_cb (main.c:426-430), ks_field (main.c:3803), the four sinks, R0564's filter, the port, the boundary,
        the record sink, the bridge (src/hal/am_input_bridge.c is not edited). [REPO; T-ID of the OFF images and the structure check, section 12]
KB-10.4 kbd_input.c gains one counter, wire_rd (uint32), and an accessor kbd_input_wire_rd(void) used by main.c's status line only. [CONV]
KB-10.5 The cost relative to today [INF, to be measured, HK6]: one acquire load of a cache line that core 3 writes only when a frame is produced (a few frames a second at most), against a
        Device-memory read of the PL011 flag register per call (uart0.c:241). The core-0 probe's "drain" slot (core0_probe.c:25-26) compares them at S3a.
KB-10.6 Core 0 calls no function of usb_*.c from the drain; its data access is the cells (g_usb_cells.kbw, g_usb_cells.kbr) only. [KB-12.4]


11. F12, THE FILTER, CAPS LOCK, THE RESET COMBO
-----------------------------------------------

KB-11.1 F12 (HID usage 0x45) is mapped by the host table (am_hostmap.c:18) to the host function MENU, leaves the unit as one HOST frame {0x0A, 0x10} on a press only (am_kbd_mcu_host,
        am_kbd_state.c:97-103), crosses the wire like any frame and reaches the menu through the bridge's fourth sink as on the RP2040 path (kbd_input.c:129-139). The menu's code is not changed
        by R0573. [REPO; ADR-0086 D1, as amended by A4.2]
KB-11.2 The order of the frames of one report is the unit's (key releases, modifier releases, modifier presses, key presses) and the wire is a FIFO: the bridge sees the order the RP2040 path
        gives. [REPO am_hid_report.c:145-200]
KB-11.3 Caps Lock: the unit's lock toggles on each press and emits MAKE (lock on) or BREAK (lock off) of $62; the release emits nothing (am_kbd_state.c:77-87) [AHRM node0175 K6]. While the menu
        is open the unit's lock keeps moving and the filter records caps_pending; at close the guest's lock is pushed to agree (ADR-0086 D2.6, "the keyboard MCU's" lock, A4.3).
KB-11.4 The reset combo (Ctrl + both Amiga keys) is detected by the unit: one RESET frame per combo (reset_sent), re-armed by releasing any qualifier (am_kbd_state.c:52-66); with the menu open the
        filter closes the menu first, then pushes the RESET (ADR-0086 D2.7). The qualifiers still transmit as ordinary MAKE/BREAK. [REPO]
KB-11.5 R-USB-KBD-LOCKRESET. The sources do not state what an A500 keyboard does to its lock when the machine is reset (AHRM node0179 "Valid for all keyboards except the Amiga 500", node0178
        "available on some A1000 and A2000 keyboards"; ADR-0034 D3.6, F-KB10 refuses to invent it). What the AHRM does state is adjacent: the lock is the keyboard's (node0175) and its LED is
        shut off at the end of the keyboard's own start-up (node0177). So P4 specifies ONLY what the unit does, which is unchanged: the reset combo does not clear caps_locked (am_kbd_state.c: it is
        cleared in am_kbd_mcu_init and toggled at line 84 only). The observable consequence, which the LED makes visible for the first time [INF from the code]: with the lock on, the combo leaves the
        LED lit; the next Caps Lock press toggles the unit's lock OFF and emits BREAK $62 (the guest's own lock having been reset with the machine), so two presses are needed. Nothing is changed;
        T-KBD shows the unit's sequence so it is not a surprise; the board reading is INFORMATION (KB-17, the answer "LED dopo il reset"), never a criterion. Owner Francesco; trigger his report
        or a primary source for the A500 keyboard's reset. [Manifest 6.4, 6.5]


12. IDENTITY, STRUCTURE AND RULE L; THE FROZEN CHECKS AMENDED WHERE THEY LIVE
-----------------------------------------------------------------------------

KB-12.1 T-ID (KB-3.8) is the proof of the OFF images; its method is R0568's build_identity_r0568.sh with the base B; the new nm rows (no wire symbol, no usbh_kbd_ symbol, no kbt/kbw/kbr member
        reference in any default ELF) are part of it.
KB-12.2 RULE L is the risk of P4 and is read on core 0's own code: R0568 SPEC 10.8 (a) and (b) apply as written to the candidate image: check_cck_structure.sh --verify and the strict comparison
        against B's F ELF, SC1 and SC2, recorded at Gate 3. Whatever they read, boot 1's rule-L row is a CRITERION (KB-17.3), not information: P4 changes core 0's per-line machine code by design
        (the drain's body), the script masks data addresses and may read SAME on a changed body, and R0568's own text makes a DIFFERS the criterion's trigger; reading it as a criterion always
        spends nothing (the boot is taken anyway) and removes the conditional. [CONV; REPO R0568 SPEC 10.8 (b); ADR-0023 D-A3.8 item 4]
KB-12.3 Rule L is lead_min_us >= -5,000 us in every window (R0558) [REPO]. On the probe image (boot 2) it is never read (R-DM-PROBE-L).
KB-12.4 R0568 SPEC 10.8 (c) / T-STRUCT-U (g) ("the functions reachable from enter_one_cck.part.0 and from the field loop's per-line hand-overs name no usbh_, usb0_ or smp_usb symbol") is AMENDED BY
        NAME for AMINDS_USB_KBD: the reachable set may name the DATA symbol g_usb_cells (the wire's cells) and no function symbol of those prefixes. Its amended form must hold on the candidate's
        ELF. [ADR-0090 A3.2; the check is amended where it lives]
KB-12.5 The drain's ELF check (new, R0573's own tests/): in the candidate ELF, kbd_input_poll references g_usb_cells (the wire) and NOT uart0_getc_nb; in every OFF image it references uart0_getc_nb
        and no wire symbol; uart0_getc_nb is referenced elsewhere only by kbd_ingest_loop (the R0422 stage, KB-3.6). The frozen drain checks are amended where they live ONLY if a name changes:
        tests/check_uart_overrun.sh (1)-(5) and (6) (the order: audio first), check_input_integration.sh:101, check_component_observation.sh:689 (the "host" group names sink_event, sink_reset,
        sink_pointing, kbd_input_poll): with the loop inline in kbd_input_poll (KB-10.2) none changes; Gate 3 re-runs them on the candidate's ELF and records. [REPO]
        THE INSTRUCTION FORMS (Gate 2 attempt 1, C10). The host model proves the SOURCE ordering of KB-4.3; what runs on the board is the instructions the compiler emits for __atomic_*(RELEASE / ACQUIRE), so the candidate's
        ELF is checked for them too: the glue's publication (a noinline function named usbh_kbd_publish, so that it can be found) contains exactly one stlr, at least one ldar (kbr.rd) and no exclusive or LSE instruction (U8);
        kbd_input_poll contains, in its wire body, an ldar (kbw.wr) and an stlr (kbr.rd) and no exclusive or LSE instruction; in every OFF image kbd_input_poll holds neither of the wire's two forms. The literal counts are read from the
        candidate's disassembly at Gate 3 and written into the check as U5's literals are. An stlr cannot be reordered before the plain stores that precede it (release semantics), so the FORM is what the check must prove.
        Self-test mutants: a plain str replacing the stlr of wr; a plain ldr replacing the ldar of wr in kbd_input_poll; a plain str replacing the stlr of rd - each fails the check. [CONV]
KB-12.6 R0566's check row M6 ("no Pi image links a unit", check_usbhid_move.sh:20, :269-289: "until P4, which amends this row by name") is amended by name: with AMINDS_USB_KBD the image links exactly the
        units and files of KB-3.10 and nothing else of src/hal/usbhid/; without it M6 holds as written. [REPO; R0566's own sentence]
KB-12.7 R0568's check_usbh_refusals.sh gains the rows: R0573-1 fires; R0568-6 is silent with the option and fires without it; R0568-4, R0568-1, -2, -3, -5 and R0572-1 unchanged. [KB-3]
KB-12.8 THE BOARD-HASH IMAGE (his D3 a). No H image carries the wire at R0573: AT-8's Oracle-with-typed-input row is P6's, read on P6's board-hash image (not on the image P6 ships: the acceptance
        reads the Oracle on "Workbench 1.3's board-hash form", Roadmap v2.4 :441; the shipped image has the flip core, the hash image has not). The Roadmap's sitting table put that boot in S3 with P4
        (:432); with his D1 a and D3 a S3 no longer coincides with R0573, and the row is read where the acceptance is (P6, :430-431). The cost of the deferral, stated: if that configuration does not
        build or the Oracle FAILs there, it is found at the milestone's last release, before the default switch. R0573 shows the equivalent on the HOST (T-WIRE: the same bytes through
        am_input_bridge_byte directly and through the ring + the wire body yield identical events, counters and port records). That the [BI] records of a typed run are then those the UART path
        gives follows from where the record is taken: the sink folds the events port_take yields, after the bridge (ADR-0070 D3, docs/adr/0070-board-hash-against-host-run.md:78-92) [INF: the
        phrase "transport-blind" is NOT in ADR-0070; it is this text's inference from where the record is taken]. HK10 is NOT-REACHED on the board. [INF; his D3 a]
KB-12.9 The shipped image kernel8-r0569-shipped.img and the rollback kernel8-r0565-shipped.img are untouched: no default image changes before P6 (AT-2).


13. REPORTING: THE RECORDS, THE COUNTERS, THE IDENTITIES THE READER CHECKS
---------------------------------------------------------------------------

KB-13.1 Log records: USBH_NOTE_* gains, APPENDED (existing values unchanged, so revision-5/6 captures stay readable): USBH_NOTE_KBT, USBH_NOTE_KBDPROTO, USBH_NOTE_LED, USBH_NOTE_KBSTAGE; and USBH_WHY_KBD is appended to DEAD's
        why list before USBH_WHY_N. The grammar is the existing one (usb_rec_t, usb_cells.h:76-85, and the record printer, usb_boot.c:444-446): in a NOTE, a (uint16) is always the SUBJECT, printed what=note_name(a); b is printed
        n=<b>; c..f are not printed today. Payloads, by subject: KBT: n = the value read (b, 32 bits; printed in hex by the extended printer); KBDPROTO: n = the interface number (b); LED: n = the completion code (b), and,
        printed for this subject only, "byte=<c> if=<d>" (the byte sent, the interface); KBSTAGE: n = the stage_n the overrun reached (b). The printer edits (usb_boot.c, under the macro, listed in KB-2): note_name gains the
        four cases "kbt", "kbdproto", "led", "kbstage"; why_name gains "kbd"; the NOTE case prints "byte=" and "if=" after n only when what == led, and n in hex when what == kbt; every existing line is printed byte for byte as
        today. The HID record's USBH_HID_SKIP (existing) also names the skipped interface. The err records of E17-E19 follow R0568 SPEC 7.2's grammar with step 17-19. [CONV; REPO]
KB-13.2 stat.kb[21]: 0 kb_rep, 1 kb_short, 2 kb_edge, 3 kb_fr, 4 kb_drop, 5 kb_hold, 6 kb_idle_ok, 7 kb_idle_stall, 8 kb_idle_fail, 9 kb_prot_ok, 10 kb_prot_stall, 11 kb_prot_fail, 12 kb_led_sent,
        13 kb_led_ok, 14 kb_led_stall, 15 kb_led_fail, 16 kb_led_last (the byte last sent), 17 kb_mount, 18 kb_unmount, 19 kb_skip (interfaces not driven: kbd proto skipped), 20 kb_wr (the producer's own copy of the
        last wr it stored, as of the snapshot; KB-4.6). [CONV]
KB-13.3 usb0_status_field (core 0, at each status line) prints, under the macro, " kb: rep=<kb_rep> short=<kb_short> edge=<kb_edge> fr=<kb_fr> drop=<kb_drop> hold=<kb_hold>
        idle=<ok>/<stall>/<fail> prot=<ok>/<stall>/<fail> led=<sent>/<ok>/<stall>/<fail>/<last> mnt=<kb_mount>/<kb_unmount> skip=<kb_skip> kbwr=<kb_wr> wr=<wr> rd=<rd>" from the stat seqlock (every kb_ field, kbwr
        included: ONE snapshot) and the two live words. THE CAPTURE (Gate 2 attempt 3, M1): core 0 reads ALL the words the status line prints or checks ONCE, into locals, at the START of ks_on_status (main.c:2820) and BEFORE ITS FIRST uart0_puts, in this order: the stat snapshot (the seqlock, retried until stable), then rd (core 0's own word), then wr (ldar), then wire_rd, then kbd_packets and the other kbd_ words the line prints (kbd_present, kbd_bad_sync, kbd_bad_frame, kbd_seq_gaps, kbd_host, kbd_host_reserved). The printed values are the captured ones, not re-read at print time. WHY: uart0_puts calls the wait hook whenever the TX ring is full (uart0.c:196-197, :218-219), the hook is hal_wait_cb, which calls kbd_input_poll (main.c:426-430), so a drain runs INSIDE the status line's own printing and advances rd, wire_rd and kbd_packets between a field printed early (usb0_status_field, main.c:2842) and one printed late (kbd_packets, main.c:2955-2966): with no capture a healthy typing run would print wire_rd != rd and wire_rd - 5 * kbd_packets < 0 and I3 would FAIL it. Before the first puts there is no hook and no drain, so the captures are of one instant of core 0's own state (the wire's rd, wire_rd and packets cannot move between them; wr only grows and is read after the snapshot, which I1b needs). The snapshot is read BEFORE wr, as I1b's derivation requires. Torn reads follow the field's existing rule (R0568 SPEC 7.3). [CONV]
KB-13.4 main.c's ks_on_status gains, under the macro, the capture of KB-13.3 at its start (one block of local reads, no puts) and its input block prints " wire_rd=<n>" beside kbd_packets from the captured values; the existing fields (kbd_present, kbd_bad_sync, kbd_bad_frame, kbd_seq_gaps, kbd_host, kbd_host_reserved,
        dm_*, uart_rx_overruns, in_refused, kbd_packets) are printed as today in text and position (kbd_packets and the kbd_ words from their captures; dm_*, uart_rx_overruns and in_refused are not identity inputs and stay read at print time). A sitting that cannot diagnose itself spends a board session to learn nothing (main.c:2895-2915). [REPO]
KB-13.5 Identities, by the reader on every status line and on the last one (each injected, section 17). THREE KINDS, because usbh_publish runs at core 3's start and once a second (usb_worker.c:190-208, 226-229): SNAPSHOT
        identities, on values published together in ONE seqlock snapshot (core 3's own; published once a second, a period, so its age is less than 2 s on any healthy run: KB-13.5 I1c), exact on every line; LIVE identities, on words core 0 CAPTURES itself at the start of the line in the order of KB-13.3 (before the first puts, M1), exact on every line;
        and CROSS-CHECKS, which compare a snapshot with a live word and are therefore inequalities, equality (I1c, I6's second half) being required only after quiescence, read against a LATER snapshot (Gate 2 attempt 1, C5: "wr == 5 * kb_fr" on a live wr and a
        one-second-old kb_fr would FAIL a healthy keyboard on most status lines of a typing run).
          I1  (snapshot) kb_wr == 5 * kb_fr (mod 2^32)  (the producer's two counts agree; frames dropped are in neither);
          I1b (cross) (wr - kb_wr) mod 2^32, read as a signed 32-bit number, is >= 0: the live index never lags the snapshot's copy. NO EQUALITY is stated for a single line (Gate 2 attempt 2, N2: two lines with an equal kb_fr compare two SNAPSHOTS,
              and a key typed after the later snapshot advances wr and not kb_wr, so 'wr == kb_wr' would FAIL a healthy keyboard);
          I1c (cross, quiescent) for a status line L and a later status line L2 at least 2 s after it (the lines' own clock, as I6): if kb_fr is the same on L and L2, then wr(L) == kb_wr(L2) and wr(L) == 5 * kb_fr(L2) (mod 2^32).
              Why it cannot fail a healthy run: the publication period is one second (last_sec) plus at most a poll interval, and L2 is at least 2 s after L, so L2's snapshot, being LESS THAN THE 2 s of the clause old (not "at most one second": the period is not a bound), was taken after L's read of wr; every frame published before that read is in L2's snapshot, and a frame published between L's
              snapshot and L's read, or after, would make kb_fr(L2) differ from kb_fr(L), which makes the premise false and the clause silent. It compares a LIVE value with a LATER snapshot, never with a snapshot older than the read;
          I2  (live, on the captures of KB-13.3) 0 <= wr - rd <= 512, rd read BEFORE wr  (core 0 never reads more than was written; the ring never holds more than it can: rd is core 0's own word and cannot move between the two reads, which are both made before the line's first puts, so no drain intervenes (M1); wr only grows,
              and the producer wrote only what fitted against an rd no greater than the current one);
          I3  (live, on the captures of KB-13.3: wire_rd, rd and kbd_packets captured with no puts, hence no drain, between them) with kbd_bad_frame == 0 and kbd_bad_sync == 0: 0 <= wire_rd - 5 * kbd_packets <= 4, and wire_rd == rd  (the bridge counts each valid frame once, am_input_bridge.c:245; at most one partial frame);
          I4  kb_drop == 0 and kbd_seq_gaps == 0 on a healthy run (an in-memory link has neither); with one keyboard, KB-6.8 makes kb_drop 0 by construction;
          I5  kbd_bad_frame == 0 and kbd_bad_sync == 0 on a healthy run;
          I6  (snapshot) 0 <= kb_mount - kb_unmount <= 1 with one interface mounted, on every line; (cross) kb_mount - kb_unmount == (kbd_present ? 1 : 0) is required only on a status line at least 2 s after the line on
              which kb_mount or kb_unmount last changed (the lines' own clock): kbd_present follows the STATUS frame through the drain (am_input_bridge.c process()) and the snapshot may be a second old, so at an
              attach or a detach the two disagree for up to a second and the reader must not call that a failure.
        T-READER injects the skew: a good log whose snapshot lags the live words by up to one publication period (a frame published, then a status line, then the next publication) reads PASS; the case 'snapshot unchanged on two lines, wr advanced between them' reads PASS (the case the deleted equality clause would have failed); a stuck-snapshot log (kb_fr and kb_wr frozen over three lines while wr advances) reads FAIL by I1c, L and L2 being 2 s apart with equal kb_fr and wr(L) != kb_wr(L2); each identity violated by one edit reads FAIL; and (M1) a good log whose wire_rd - rd and wire_rd - 5 * kbd_packets differ by one frame (the skew a drain inside the line would have produced) reads FAIL, because the capture rule says the line cannot carry it. The code's order of captures (snapshot, rd, wr, wire_rd, kbd_packets, all before the first uart0_puts of ks_on_status) joins the ELF/source checks of Gate 3 as a reading (KB-12.5); I6's 2 s is one clock of the lines and the same "less than" margin applies.


14. THE HOST TESTS, THE MUTANTS (registered in R0573's own tests/; a release's NEW tests go in its own tests/)
--------------------------------------------------------------------------------------------------------------

KB-14.1 The tests (each a COMMAND of verify and a DEPENDS entry; all host, none on the board):
  T-ENC-K   usbh_trb_setup_out, usbh_trb_data_imm, usbh_trb_status for the three requests against the literals of KB-7.7 typed in the test; the existing encoders' T-ENC-U goldens unchanged.
  T-CELLS   the layout (offsets, sizes, KB-4.1), the ring's protocol on a two-phase model and under a scripted second thread (wrap, full, empty, one frame at a time, the 16-byte bound, the order
            "data stores then stlr wr"; "read then stlr rd"), kbt's magic protocol (core 0 order; core 3 disabled glue on a wrong magic), stat.kb's seqlock.
  T-WIRE    the wire against the UART path on recorded frame streams: the same bytes through am_input_bridge_byte directly and through ring + kbd_input_poll's wire body yield identical events,
            counters and, with the port, identical records ([BI]); the frames come from am_packetizer for scripted HID report sequences (the golden); a drop, a gap and a STATUS detached are
            scripted; T-FILTER's P1-P4 are re-run through the wire (ADR-0086 D2.9's technique).
  T-KBD     the glue against R0568's fake xHCI (fake_xhc_u.c, fake_dev_u.c) extended with a keyboard device (scripted boot reports; STALL, error and timeout answers per request; the OUT data stage in
            the fake's control model; a non-coherent DMA model for the TRBs): the sequences E17-E18-E16-mount-LED; every row of KB-17.4 that is a glue behaviour; two keyboards; first report
            holding a key; F12; Caps Lock with and without a request in flight; the reset combo with the lock on (KB-11.5); removal during a held key and during SET_REPORT; DEAD; the held pipe
            (ring full, resumed); the drop and its resync; ErrorRollOver; wrong length; wrong magic; the worst report of KB-6.7 (7 modifier edges, 6 + 6 keys, one RESET: 20 frames, 100 bytes) through the stage; E17 failing after its retry (the keyboard is
            kept, KB-7.5); the fake's TT model with Clear_TT_Buffer, its direction bit asserted on a failing SET_REPORT, data stage and status stage (F40), and the OUT request's fail_dir cases (KB-7.6); the stage guard (KB-6.5) with the
            stage reset first; tagging fakes that show each unit's indirect site reaches only its own callback (K8's table).
  T-ID      KB-12.1; T-ID2's nm rows; the frozen-view check (r0542_frozen_view.py) resolves AM_CORES_USB_KBD OFF with no declared patch.
  T-K-ELF   check_usb_worker.sh with K1-K9 and KB-5.7's exception on the candidate's ELF and --selftest (one mutant per rule and per clause of the exception, each failing its rule and no other); the U1-U12 rows unchanged on the worker range.
  T-K-NAMES KB-5.5: usb_kbd.o's undefined symbols name nothing of the port, a model, the menu or the bridge; core 3's text names no uart0_.
  T-DRAIN   KB-12.5 (the ELF check of the drain: wire vs UART body; and the instruction forms, the ldar / stlr of the publication and of the drain, with a plain-instruction mutant each).
  T-READER  tests/target/read_s3a.py on recorded and injected logs (KB-17.5): every foreseen failure of KB-17.4 injected as one edit of a good log, the verdict printed and equal to the table's; and the reader's own false-FAIL guards: the snapshot skew (KB-13.5) and both LED answers (KB-17.3).
KB-14.2 The mutants of the new code (the project's K-series style; each must be killed, a survivor argued): the stlr of wr before the data stores; rd stored before the bytes are read; the 16-byte
        bound removed; re-arm before the copy (F20); the civac of the report removed (F21); the room test removed (arm always); the drop's am_hid_report_init removed; SET_PROTOCOL after the arm;
        TRT 3 for the OUT request; DIR IN on the data stage; IDT cleared; the LED byte inverted; the coalescing removed (two queued jobs); unmount not called on disarm; STATUS detached not published on
        DEAD; the magic test removed; a unit callback pointer replaced by a non-glue function (K3); a plain str for the stlr of wr, a plain ldr for the ldar of wr, a plain str for the stlr of rd (KB-12.5); the OUT request's fail_dir left as for an IN op (F40); the stage
        guard calling usbh_dead from a callback (K1, K8); E17's failure abandoning the device (KB-7.5). The list is final at Gate 3; the tool is mutate_usbkbd.sh in R0573's tests/ (the R0536/R0568 form).


15. ACCEPTANCE (final at Gate 1; revises the Release Document's proposal)
--------------------------------------------------------------------------

AT-1  ADR-0090 A3, ADR-0086 A4 and ADR-0093 (section 20, O1) RATIFIED by him after a blind Gate 2 and before any code.
AT-2  With AMINDS_USB_KBD=OFF every image of KB-3.8 cmp-identical to B (kernel8.img and ELF); no default ELF holds a wire symbol (T-ID).
AT-3  Rule L on core 0: check_cck_structure.sh --verify and the strict comparison read and recorded (KB-12.2); R0568's clause (c) amended by name (KB-12.4) and holding; boot 1's rule-L row is a criterion.
AT-4  The option builds; R0573-1 fires; R0568-6's lift is exact (KB-12.7); check_usb_worker.sh with K1-K9 and U1-U12 and its --selftest, the den and flip scans, the drain checks (KB-12.5),
      check_rpi4_boot_image.sh, check_usbhid_move.sh (M6 amended) pass on the candidate's ELF.
AT-5  T-ENC-K, T-CELLS, T-WIRE, T-KBD, T-K-NAMES, T-DRAIN pass; every foreseen failure of KB-17.4 is injected on the PC and shown distinguishable, or declared NOT SEPARABLE in advance (the one list of KB-17.4: F14, F33, F35, F37 when the loading line prints no hash, F39).
AT-6  The mutants of KB-14.2 killed (survivors argued); the frozen checks amended where they live.
AT-7  The full verify, VERIFY_EXIT=0, on a fresh clean clone of the code commit, alone under the timing lock (/home/francesco/aminds-build/.timing.lock).
AT-8  S3a (his), read by read_s3a.py (KB-17.3): from a diskette that boots to a Shell (his D4 a: KB-17.2) the keyboard types; Caps Lock locks and the guest agrees; the LED follows (his yes/no; text and LED are compared only if it does, KB-17.3);
      the reset combo resets; F12 opens the menu and the swap is made from it; unplugging the keyboard with a key held releases it; rule L holds in every window of Spooky Town with the
      keyboard attached up to "menu opened" (criterion); the probe's drain slot is recorded against the UART path's (information). The Oracle-with-typed-input row is NOT read at R0573: it is P6's
      (his D3 a, KB-12.8). An INVALID boot is repeated once; a FAIL is the board's answer (a corrective release, not a retry).
AT-9  Every HK of section 16 recorded CONFIRMED, REFUTED or NOT-REACHED.


16. THE HYPOTHESES (each with its signature, written BEFORE the sitting)
------------------------------------------------------------------------

HK1   SET_IDLE and SET_PROTOCOL(boot) on the receiver's if0 (and on any keyboard of his) complete, or STALL harmlessly, through the TT. CONFIRMED: kb_prot ok >= 1 on the interface that types;
      REFUTED: a STALL on E18 on the interface that should type (kbd skip proto) or a failure of E18 with abandon (a failure of E17 is information: the keyboard is kept, KB-7.5).
HK2   The OUT data stage of SET_REPORT completes through the TT and the LED lights. CONFIRMED: kb_led_ok >= 1 AND his "il LED segue si"; REFUTED: kb_led_stall or kb_led_fail on the typing
      interface; "ok and dark" is F14 (NOT SEPARABLE: reported as "acknowledged, dark", the device's property, R-USB-KBD-LEDDEV).
HK3   if0's reports after SET_PROTOCOL(boot) are 8 bytes in the boot layout. CONFIRMED: kb_rep > 0 and kb_short == 0; REFUTED: kb_short > 0.
HK4   With idle 0 the keyboard reports on change and no key sticks in a run of typing and a hot-plug (S2b's 138 reports in 495 s are consistent, [INF]). CONFIRMED: his "nessun tasto bloccato si" and
      the identities hold; REFUTED: a stuck key with I1-I5 holding (a lost report: KB-7.4's cost; a corrective release restores the default idle).
HK5   The units' stack and time on core 3 fit U12 and the poll. CONFIRMED: stk <= 4,096 on the last status line and no "dead".
HK6   Core 0's drain with the wire costs no more than the UART's. CONFIRMED: the probe's drain slot <= R0562's recorded UART figure (Gate 3 quotes the figure and its file); information.
HK7   Rule L holds on Spooky Town with USB on and a keyboard attached: lead_min_us >= -5,000 in every window up to "menu opened"; throttled 0 (S2b: 99 windows, information).
HK8   The receiver delivers every press and release when awake. CONFIRMED by his statement; a loss on the radio is NOT SEPARABLE from F8-class defects only by the identities (I1-I5 hold when the
      loss is upstream of the controller).
HK9   Hot-plug releases keys: unplugging with a key held gives one STATUS detached frame and the guest's key goes up (his answer; kb_unmount; dm_orphan 0).
HK10  The Oracle on Workbench 1.3's board-hash form with typed input PASSES and the replay equals the [BI] record. NOT-REACHED on the board at R0573 (his D3 a: P6 reads it); shown on the host by T-WIRE.


17. THE SITTING S3a AND EVERY FORESEEN FAILURE
----------------------------------------------

17.1 WHAT THE PC DECIDES (so the board is asked only for the rest, his rule). Before any image: the ring and the wire's protocol (T-CELLS), the wire against the UART path (T-WIRE), the glue's
  sequences, STALLs, timeouts, removals, DEAD, the held pipe, the drop (T-KBD), the encoders' literals (T-ENC-K), the rule set (T-K-ELF), the OFF images (T-ID), the drain's reference (T-DRAIN), the
  reader on every injected failure (T-READER). What only the board knows: the devices' real behaviour (HK1-HK4, HK8, HK9), the LED lighting (HK2), the drain's cost (HK6), rule L (HK7).

17.2 THE BOOTS (his table form; one visit; the sheet in Italian is docs/gate1/sitting_plan.md; sha256 of each image at Gate 3). Nothing but the keyboard in the Pi's sockets; the Pico plugged and idle:
  | boot | kernel (folder)                                                                  | log name           | to verify |
  | 1 | kernel8-r0573-s3a-f/  (AMINDS_USB_HOST + AMINDS_USB_KBD, the shipped configuration, drives off)  | r0573_s3a_f.log    | Spooky Town in DF0: rule L in every window up to "menu opened" (criterion); a few keys pressed during the demo; then, IN THIS ORDER: F12 opens the menu; the typing diskette (17.2a) is selected there (the swap only inserts it); Ctrl-Amiga-Amiga resets the guest; the Shell appears (his answer); typing in it; Caps Lock twice (guest lock and LED agree); the reset combo again; unplug the keyboard with a key held, replug (no stuck key, LED restored); his answers |
  | 2 | kernel8-r0573-s3a-p/  (the same with AMINDS_CORE0_PROBE)                         | r0573_s3a_p.log    | Spooky Town: the probe's "drain" slot recorded against R0562's UART figure; no rule-L criterion on this image (R-DM-PROBE-L); the keyboard counters sane (a real P4 boot) |
  Rollback: kernel8-r0569-shipped (and kernel8-r0565-shipped). No third boot: the board-hash boot is P6's (his D3 a, KB-12.8). If R0572's sitting is still pending when the images are
  ready, the boots may join its visit (his choice at Gate 4; G0 5.3 (5)). Everything the guest shows with a mouse is out: the image reads no mouse or joystick (they are on the RP2040's UART
  path, not read).
17.2a THE TYPING DISKETTE (his D4 a). The stock Workbench 1.3 does not leave a Shell open (its startup-sequence ends with LoadWB and endcli: releases/R0531_Lost_Sector/docs/gate0_research.md:150
  [REPO, quoting the stock disk]). The sitting therefore uses a diskette of /aminds/disks (the card's catalogue: src/hal/rpi4/am_disk_menu.c:499, am_storage_rpi4.h:5) that boots to a Shell without
  the mouse: (i) one of his own, if he has one and names it; else (ii) a Workbench 1.3 copy whose startup-sequence keeps the CLI open, prepared by the session FOR THE CARD ONLY, as R0470 did
  (releases/R0470_Input_Integration/docs/gate4_sitting3.md:34-36: the prepared copy, sha 556d722c..., reached "1>"; the original, 921ccb7e..., did not). That copy is a file edit, not code; it is never
  committed and no ADF byte enters any evidence (the repository keeps ADFs read in place; his D4 a is the yes to this departure, which holds for this copy and this sitting). Its name and sha256 go into
  the sheet at Gate 3; a Workbench copy's mouse-less desktop is NOT used (the image has no mouse). The F12 menu lists the catalogue and Invio selects (R0569's sitting plan:
  releases/R0569_Disk_Menu_Long_Names/docs/gate0/sitting_plan.md:29-36 [REPO]); the swap takes effect at the next guest reset (Ctrl-Amiga-Amiga), which is why the order above is fixed.

17.3 THE READER (tests/target/read_s3a.py, R0573's own; criteria written before the sitting, each cause injected on the PC, KB-17.5):
  INVALID (not a reading; the same boot repeated once; a second INVALID stops and he is told): no "[USBH] boot start=" line; two "=== Aminds IMAGE" lines (the board rebooted); the banner lacks
    " usb-host=on usb-kbd=on" (wrong image); a wrong sha in the banner; capture late (the banner or an initial SD line missing); the log ends before two minutes without FATAL; the log unreadable (exit 2); the swap's log line does not name the sheet's diskette, or no reset follows the swap (F36, F38); his answer
    "la Shell e' comparsa" = no with the keyboard otherwise healthy (the diskette or the order, not the keyboard: F37; the typed-text and Caps Lock rows are then not a reading).
  FAIL (valid and failed: not repeated): "dead" or FATAL or "WARNING flip-mbox"; boot 1: kbd_present false at the end; kb_rep == 0; kb_prot ok == 0 on the interface that types (HK1); kb_short > 0
    (HK3); any of I1-I6 violated (as KB-13.5 states them: the cross-checks are inequalities, so a healthy log read one second after a publication is never a FAIL); kb_drop > 0 with one keyboard; dm_orphan > 0; stk > 4,096 (HK5); rule L violated in a window before "menu opened" (HK7); his "tastiera accesa, associata e usata" = no; "nessun
    tasto bloccato" = no; "il testo va in maiuscolo con il Caps Lock acceso e in minuscolo spento" = no (the guest's lock follows the presses whatever the LED does); "il LED segue" = si AND "la spia e il testo concordano" = no
    (text and LED are compared ONLY if the LED follows at all: Gate 2 attempt 1, C7). Boot 2: banner and counters sane only.
  INFORMATION (never a FAIL): HK2's LED answer ("il LED segue si/no"; with "no" and the request acknowledged in the log the row "spia e testo concordano" is not applicable and the result reads "acknowledged, dark", F14, KB-8.7), "LED dopo il reset acceso/spento" (KB-11.5), HK6's figure, rule L after "menu opened", the receiver's sleep behaviour.
  S3a VERDICT = PASS when boot 1 is PASS (his answers included) and boot 2 is valid.

17.4 EVERY FORESEEN FAILURE (Gate 3 injects each on the PC before an image is delivered, his rule 3; "NS" = declared NOT SEPARABLE in advance). Signature = what separates it from its neighbours.
  F1  no boot keyboard enumerated (class 3/0/0 only): fake; ifx present, mnt 0/0, rep 0, idle/prot 0, kbd_present false.
  F2  SET_IDLE STALL: fake; idle=0/1/0, prot ok, rep > 0 (still driven), no error record.
  F3  SET_PROTOCOL STALL: fake; prot=0/1/0, note kbdproto, skip=1, rep 0 while xfer > 0, kbd_present false.
  F4  E17/E18 error or timeout through the TT: fake, no completion in the bound; err record step 17/18, one retry. E17: kb_idle_fail 1, the enumeration continues to E18, the keyboard is kept (prot ok, rep > 0);
      E18: abandon, "gone" reason abandon, prot fail 1.
  F5  report of the wrong length: fake; short > 0, no frame from it, prot ok (distinct from F3).
  F6  ErrorRollOver in all six slots: scripted; no key frame, modifiers still diffed; the counts equal the unit test's.
  F7  ring full: core 0 not draining; hold > 0 (backpressure) first; with two keyboards drop > 0, then kbd_seq_gaps > 0 and the bridge's release-all; wire_rd lags; bad_frame 0 (so not F8).
  F8  torn or corrupt frame (wr published before the bytes): the model's reorder; kbd_bad_frame or bad_sync > 0 with drop 0; I3 or I5 violated; the stlr-order mutant killed.
  F9  the drain not running (an image whose kbd_input_poll still reads UART0): ELF check KB-12.5 fails; on a log: fr grows, wire_rd 0 from the start, then hold grows and the keyboard goes silent (not F7: no drop, no gap).
  F10 core 3 DEAD mid-typing (fake HSE or guard): DEAD record with its why, one STATUS detached frame, release-all, keys stop, the machine runs.
  F11 unplug with a key held: gone (detach), kb_fr + 1, the bridge's BREAK for the held code, kbd_present false, dm_orphan 0.
  F12 unplug during SET_REPORT: the removal's records first; led=...fail or no outcome; no op left pending on the freed slot (the purge).
  F13 SET_REPORT STALL: led=1/0/1/0, no retry, the unit's lock and the guest's unaffected.
  F14 SET_REPORT acknowledged and the LED stays dark: NS from success in the log; his "il LED segue" decides (R-USB-KBD-LEDDEV).
  F15 two keyboards: spurious edges of the shared am_hid_report_t: pre-existing, shown, registered, not fixed.
  F16 first report after a mount holds a key / F12 held at mount: one MAKE per key held; one MENU (ADR-0086 D1.3).
  F17 Caps Lock: press, release, press, release: MAKE $62, nothing, BREAK $62, nothing; the LED sent on each change; at mount the LED re-sent with the current lock; with and without a request in flight (coalesced).
  F18 the reset combo: one RESET frame, re-armed by a release; with the menu open the menu closes first.
  F19 F12 through the wire: a HOST frame, no key; the menu opens; keys withheld; the close pushes the lock's difference; dm_orphan 0.
  F20 the report buffer re-armed before the copy: mutant killed (the next report's bytes seen twice or the first lost).
  F21 stale cache on the report (no civac): R0568's non-coherent fake; mutant killed.
  F22 the OUT data wrong (IDT unset, TRT 3, DIR IN, byte inverted): the literals of KB-7.7 and the non-coherent fake; the byte equals 0x02 or 0x00 exactly.
  F23 core 0's per-call bound: a flood of frames; the loop does not exceed 16 bytes a call; wire_rd lags fr.
  F24 the option OFF: every default image identical (T-ID).
  F25 (reserved: the hash image, KB-12.8: not read at R0573; no injection).
  F26 the wire and the UART in one image: impossible by construction; the ELF check of the body (KB-12.5) is the proof.
  F27 power or cable lost, capture late, wrong folder, wrong image: INVALID classes of KB-17.3 or NS (cable lost mid-run is the log ending early).
  F28 kbt not written or a wrong magic: fake core 0 skips the tables; note kbt, kb counters 0, no keyboard, the host stack otherwise unaffected (distinct from F1 by the note).
  F29 the held pipe resumes: ring full then drained; hold > 0 then reports resume; no key lost (T-KBD).
  F30 a drop's resync: after a drop the next report MAKEs the keys still held, after the bridge's release-all.
  F31 K-range violations (blr outside the units, a function address formed outside usbh_kbd_init, a non-glue callback, .rodata in a unit object, a memset call): K1-K4 mutants, each failing its rule alone.
  F32 stack: stk > 4,096: K8's mutant and the painted mark (HK5).
  F33 the receiver asleep or its radio dropping a key: NS from a device-side loss; his answer (HK8).
  F34 rule L fails in boot 1: a FAIL (criterion); the probe's slots (boot 2) say where; it is the board's answer, a corrective release; not repeated.
  F35 core 3 hung without DEAD: NS in the log except by "polls" not advancing (the existing stall trigger); keys held stay down (KB-9.5, R-USB-KBD-STALL).
  F36 (his D4 a) the wrong diskette is selected in the menu (another title): fake menu outcome; the swap's log line names a diskette other than the sheet's; INVALID (not a keyboard reading);
      the reader compares the name [Gate 3 reads the exact line the image prints at a swap; R0569's plan names "la riga del caricamento col nome intero"].
  F37 the card's copy is not the prepared one (the stock Workbench 1.3, which leaves no Shell, or a stale copy) or the diskette boots to something else: the log may carry the same name: separable
      only if the loading line prints the diskette's hash (R0470's image did: gate4_sitting3.md:34-36; Gate 3 reads whether this image's line does), else NOT SEPARABLE from F38 in the log and told
      apart by his answer "la Shell e' comparsa si/no" and the diskette's name; reported INVALID, not a keyboard FAIL (the sheet states this in advance).
  F38 the order is wrong (Ctrl-Amiga-Amiga before the selection, or no reset after it): a RESET frame counted with no swap line before it,
      or a swap line with no RESET frame after it; the guest restarts Spooky Town or stays in it; INVALID; the sheet prints the order and the reader checks it.
  F39 (D5, INFORMATIONAL: the sheet asks him to write ISO or ANSI) the form factor in the table is not his keyboard's: the table is data and the log cannot show it; NOT SEPARABLE by the log; his observation of the two keys
      ($30 beside the left Shift, $2B beside Return on an ISO keyboard) is information, never a FAIL.
  F40 (Gate 2 attempt 1, C4) SET_REPORT fails behind the TT: the fake's TT model; a STALL, then a timeout, on the LED request's data stage and on its status stage; Clear_TT_Buffer is sent once per halting failure with wValue bit 15 = 0 (OUT)
      for the data stage and = 1 (IN) for the status stage (USB 2.0 Table 11-18), endpoint 0, the keyboard's device address; the same table row for an IN control op is unchanged (T-ENUM goldens); led=...stall/fail 1, no retry, the
      keyboard's pipes keep re-arming; the mutant "fail_dir as for an IN op" is killed.
  COUNT AND LISTS (the one place; every other text refers here). Failure modes F1-F40 with F25 reserved: 39 foreseen failure modes. NOT SEPARABLE in advance (declared, not injected): F14, F33, F35, F37 (when the loading line
  prints no hash; separable when it does) and F39. Every other row is injected on the PC with its signature before an image is delivered.

17.5 The injections are R0573's own: tests/target/inject_s3a.py with a table printed as R0572's rule3_injections.txt is ("62 of 62" is the form); a reader defect found by an injection is fixed and
  recorded before the images are delivered. The table also carries the reader's false-FAIL guards (T-READER, KB-14.1): the snapshot skew of KB-13.5 and both LED answers of KB-17.3.


18. THE REGISTER (rows this release opens, carries or closes)
-------------------------------------------------------------

R-USB-HID-CLASSREQ     CLOSED by KB-7 (the class requests are sent; R0568's register row).
R-USB-RULEL-S2         carried: read again on the candidate (boot 1's criterion, HK7).
R-USB-LSFS-SPEED       carried: an FS keyboard behind the TT is read by HK1-HK3 (owner P4 as A2 says).
R-USB-KBD-LOCKRESET    (new) KB-11.5. Owner Francesco; trigger his report or a primary source for the A500 keyboard's reset.
R-USB-KBD-MULTI        (new) KB-6.11. Trigger: his use of two keyboards.
R-USB-KBD-LEDDEV       (new, informational) KB-8.7, F14. Trigger: his "il LED segue" answer.
R-USB-KBD-STALL        (new) KB-9.5, F35: a core-3 hang without DEAD leaves keys down. Owner P6; trigger: a "polls" stall trigger seen with a key held.
R-USB-KBD-DROP         (new) KB-6.6: a drop with a Caps Lock edge leaves the unit's and the guest's locks different. Trigger: kb_drop > 0 on any capture.
R-XD-USBXD             (R0572's) owner P6 by his D2 a; trigger: the image carrying both is planned (ADR-0086 A4.5).
R-USB-HASHUSB          (new, from his D3 a) the board-hash image with the wire: needs ADR-0090 D2.2 (its need of the flip core and its refusal with the hash image) and U1's wording changed, a new
                       CMake combination and a new justification that the hash is not perturbed by a live core 3 (HK10); ADR-0084 D15.3 is untouched (annotation at most). Owner P6 (KB-3.4, KB-12.8).

19. GATE 3'S ORDER OF WORK, AND THE CORRECTIONS OWED
-----------------------------------------------------

19.1 Order: (1) the base: cut from main AFTER R0572's freeze-merge (G0 5.3 (2)); the tests first, on current main if R0572's sitting is late (the fake's keyboard model, T-ENC-K, T-CELLS, T-WIRE do not
  depend on the images), each cited line re-read at the base and every shift recorded; (2) the encoders and T-ENC-K; (3) the cells and T-CELLS; (4) the glue and T-KBD against the fake; (5) core 0's
  tables and drain, T-WIRE, T-DRAIN; (6) the rule set K1-K9 and its --selftest on the ELF; (7) T-ID on every OFF image; (8) the reader and its injections; (9) the images (sha256 into the sheet,
  the structure check's reading written into KB-12.2's record); (10) the mutants; (11) the verify, alone under the timing lock.
19.2 CORRECTION OWED (a comment only, no behaviour; found at Gate 0, G9): usb_host.h:161 and :166 and usb_xhci.c:154 cite "Table 6-26, p.441" for the Setup Stage TRB's IDT bit, Transfer Type and
  length. In the pinned text layer (868295.txt, page markers equal to the printed page numbers) Table 6-26 is at p.431 (bits 0-8) and p.432 (bits 17:16); the bit values the code uses are right
  (IDT bit 6, TRT 17:16 with 0 none, 2 OUT, 3 IN). Gate 3 corrects the three comments where the encoders are edited anyway; T-ENC-U's goldens carry values, not pages. [REPO, PRIMARY]
19.3 If Gate 3 finds that the units' objects contain a call this text did not foresee (a clone, a helper, a memset in spite of KB-3.10's flags), it stops and records it: the fix is a flag or a
  rule-set clause ratified by him, never an edit of a unit and never a silent widening of K1.
19.4 Should a board-hash image with the wire be wanted before P6 (his D3 a says it is P6's), a Gate 1 revision is needed first; Gate 3 does not improvise it.


20. OPEN POINTS
---------------

O1  ADR-0093 (the virtual keyboard MCU and the wire: its decisions are this text's sections 3-11 with the grades above) is DRAFTED: docs/adr_0093_draft.txt (D1-D18; its Amends table: ADR-0034
    A2.4's rows (the packet contract sections 1, 3, 6; ADR-0034 D4's link text; ADR-0068 D4 and A1.D3; ADR-0079 D2.3; ADR-0090 D6.3, D6.4, D11.2-D11.4, D12, D13, D14.1, D14.3, the register) and
    ADR-0090 D14.4 ("Core 0 reads nothing of USB per line (D16.3)", docs/adr/0090-native-usb-host-stack.md:900), an ANNOTATION: in a wire image core 0 reads g_usb_cells per kbd_input_poll call,
    KB-10.2, admitted for D16.3's clause (c) by A3.2 (5)). ADR-0090 D6.1 (the DMA block) is CITED, NOT amended: the OUT data stage uses immediate data and no buffer (KB-7.6; A3.4). It goes to
    the blind Gate 2 with sections 3-13 and 14-17 of this text.
O2  D3: ANSWERED a (docs/gate1/risposte.md): KB-3.4, KB-12.8, AT-8, R-USB-HASHUSB written under it.
O3  D4: ANSWERED a: 17.2a, AT-8, F36-F38; the diskette's name (his own, or the prepared copy's) and sha256 go into the sheet at Gate 3.
O4  The K range (KB-5.2): Gate 2 attempt 1 judged it a change of the rule set's LIST, not of its contract, on condition that B1, C2 and C3 be repaired (they are, in this revision: KB-5.7, K1, K2, K8); the judgement
    goes to him with A3 (the review's list, item 1); the stated consequence if he reads it as a change of contract is a return to Gate 1.
O5  ADR-0086 A4 is drafted against A3 as it stands on origin/r0572-gate0 (not in main): if R0572 does not merge first, the letter and A3.11's text change (A4 header).
O6  The questions went through a fresh agent's check (docs/gate1/question_check_gate1.txt) and its corrections are applied here. D5 (the ISO/ANSI keymap) went through the same check
    (docs/gate1/question_check_d5.txt) and came back as NOT A QUESTION: it is an informational line of the sitting sheet (KB-10.1, O10).
O7  The two-keyboard ring guarantee (KB-6.8) is by arithmetic on one interface; a keyboard with two boot interfaces (rare) shares it; R-USB-KBD-MULTI.
O8  HK1's reading of a STALL behind the TT cannot separate a device STALL from a reflected error (KB-7.5); the receiver's behaviour decides.
O9  Gate 3 reads, and does not guess here: the err-record grammar for steps 17-19 (R0568 SPEC 7.2); whether the H or probe configurations
    accept USB_KBD in CMake exactly as stated (KB-3.3).
O10 D5 (his keyboard's form factor, ISO or ANSI; KB-10.1): INFORMATIONAL, not a decision and not a question to him: the sitting sheet has him write "ISO" or "ANSI" for the register; the ISO constant stands; F39 (information).
O11 ADR-0093's "For the coordinator" items 4-6 are RESOLVED in draft 3 (item 4: one dated line on ADR-0068 A1.D3, no edit of its text; item 5: the contract's amended sections 1, 3, 6 are written out as quoted text; item 6:
    kbr.rd is flow control, not the reserved reverse channel, a DECISION: D3 item 5).
O12 The decisions this redraft makes inside the approved scope, for his ratification with the ADR texts and not as separate questions: the named exception for am_keymap_modifier and k_modifiers (KB-5.7); SET_IDLE(0) kept (KB-7.4);
    a failed SET_IDLE does not abandon the keyboard (KB-7.5); the worst report is 100 bytes, not 105 (KB-6.7); the callbacks stored at init (KB-6.2); the stage guard's DEAD why (KB-6.5); the corrected direction inference (KB-7.6).


21. DATED NOTES AT GATE 3 (2026-11-28; "Fixed, not worked around"; nothing above is edited: the ratified text stands and these notes annotate it; the record is docs/gate3_record.txt)
--------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
N-1 (KB-12.9, 17.2, AT-2 and the Release Document's SITTING and ROLLBACK name kernel8-r0569-shipped.img and kernel8-r0565-shipped.img as the shipped image and the rollbacks): R0572 FROZE and merged 2026-11-28. The shipped
    image is kernel8-r0572-shipped.img (sha256 6366562a...); the sitting's rollback and T-ID's identity reference are kernel8-r0572-shipped (I1 PASS); kernel8-r0569-shipped.img is the older rollback.
N-2 (AT-3, KB-12.2): check_cck_structure.sh's base moved at R0572's freeze to R0572's F Spooky image (4aae81fe); AT-3 compares against it. Candidate reads DIFFERS (drive-less against a base with the drives), explained and shown SAME against the drives-OFF control.
N-3 (KB-1.4, KB-3.5): AMINDS_EXT_DRIVES is ON in the default image; with AMINDS_USB_HOST it is a deny term of the computed default; the candidate images build drive-less ("R0572 ext drives: OFF"), the shipped image is unchanged.
N-4 (KB-3.1, "no patch expected"): one declared patch of the board CMakeLists IS needed (the seventeenth frozen-view layer R0573_DECLARED). (KB-12.1): the nm pattern also matches the base's ks_kbrst_prime; the matched set must equal B's.
N-5 (KB-13.5 I6): see docs/gate3_record.txt section 10 and question Q-I6: the cross-check as written fails a healthy log after an unplug; the reader's reading is the one stated there; his to ratify.
N-6 (2026-11-29, after the verify's attempts 5 and 6): tests/check_flip_mbox.sh (R0546) admits usb0_kb_capture, usb0_kb_cap_rd and usb0_kb_cap_wr in usb_boot.c's closed chain (e) and
    roots them in (f), which proves they reach no mailbox function (28c97630); usb_cells.h's two size assertions spell 640 as 128 + USB_KBW_N and 128 + 2u * 256u, because
    R0461's check_display_window_spelling.sh bans the literal in src/ (b42c8e2d; no object byte changes, the S3a images rebuilt cmp-identical). The comments of 48c586f2 and
    a7b46381 that said "RATIFIED by Francesco 2026-11-26" were reworded: that ratification did not name those files.
N-7 RATIFIED 2026-11-29: Francesco, to the question "R0573 (tastiera USB), Gate 3: ratifichi le note datate? ...", answered "a: ratifico tutte (Recommended)" (docs/gate3/risposte.md):
    the reading of I6 (N-5: judged only where the next line repeats mount, unmount and kbd_present), the readings of A3 (K2 and K8 by the ELF's own functions, K8's bound on the
    heaviest path entering the K range, the seventeenth frozen-view layer, M5, the boot-image bound 2 MiB), and the four earlier releases' checks widened (R0567 T-STRUCT (a),
    R0543's and R0536's mutation runners, R0546's check_flip_mbox.sh). Settled by the session within the ratified text and told him for information: kb_hold stays information;
    his row 7 "no" stays a FAIL as the sheet says; HK6 reads R0562's raw figure 3,091.05 cycles a line, information only; K7's anchored form is the case the text foresaw.
N-8 (2026-11-29, Gate 3b: back to Gate 3 after S3a's first reading, docs/gate4/s3a_reading_1.txt; nothing above is edited, the ratified text stands and this note annotates it). The sitting S3a
    ran the two Gate 3 images (F 1b7a7c53..., P 2d05a5c3...) once, 2026-11-29; the reader's verdict was FAIL, and the cause was two defects of R0573's own. HIS ANSWER, to the question "R0573,
    seduta S3a: non passa per due difetti miei, tutti e due trovati ... Come procediamo?": "a: correggo dentro R0573 (Recommended)" ("Si torna al Gate 3 di R0573 con una nota datata. Il core 0 non
    legge il filo prima di kbd_input_init (solo nell'immagine USB, quella di serie non cambia). Il lettore segue i riavvii. Aggiungo le prove sul PC per entrambi i casi, rifaccio il verify e le
    immagini, poi una nuova seduta S3a di due avvii.").
    (1) THE CODE (KB-10.2, KB-12.4, KB-13.5 I3, I6). Core 3 publishes the keyboard's STATUS attached frame (5 bytes) at mount, right after "[USBH] boot start=1" (log line 36 of the F capture);
        core 0 drains the wire from hal_wait_cb (main.c:429), which every UART TX wait of the boot's prints runs, BEFORE ks_on_start's kbd_input_init (main.c:2790) re-initialises g_bridge
        (am_input_bridge_init): the frame reached the bridge (packets 1, present true) and was then wiped (packets 0, present false); g_wire_rd, the module's own count, was not reset. Nothing
        re-sends the attach. The log shows exactly this on every status line of both boots: kbd_present false, kb_mount - kb_unmount = 1, wire_rd - 5 * kbd_packets = 5 (t=5: wire_rd 5, packets 0;
        t=40 of boot 1's last segment: 2870 and 573, present true only after the step f's re-plug sent a fresh attach frame, after the init). So the fault is the presence state and the identities that
        read it, not the keys (his answers: the keyboard typed, the lock locked, the reset combo reset, F12 swapped, nothing stuck). THE UART image has the same drain-before-init order, but
        the RP2040's frames reach it later (R0562's c3b log: present becomes true once keys are typed), and no default image changes. THE FIX, under AM_CORES_USB_KBD ONLY: kbd_input.c holds
        a core-0-private word g_wire_live, 0 at start; kbd_input_init sets it as its LAST statement (after the bridge, the port and the menu are initialised: nothing of the init reads the wire);
        the wire body of kbd_input_poll reads kbw.wr (the ldar), kbr.rd and the 16-byte bound exactly as KB-10.2 states, then takes n = 0 while g_wire_live is 0: no byte is read, no
        stlr of kbr.rd, no am_input_bridge_byte, wire_rd unmoved. The bytes wait in the 512-byte ring (KB-4.1), where core 3's room test, hold and drop (KB-6.6, KB-6.9) are what they always
        were: a ring that fills before the init holds back core 3's re-arm and, in the limit, drops a whole group with a SEQ gap the bridge sees at the next packet (T-PREINIT scenario b). The
        ldar/stlr protocol (K, D5), the per-call bound 16, and the place of am_disk_menu_host_step (the last statement of kbd_input_poll, run before the init as it is in every default image) are
        unchanged. Nothing else of kbd_input_poll or of the menu depends on being polled before the init: the host step on the zero menu is what the default image has always done before the init,
        and the sinks, which would have fed the menu and the port, are not wired until the init. THE PROOF: T-PREINIT (tests/host/test_usbk_preinit.c; r0573_preinit_a and _b, one process a
        scenario because the module's state before the init is the board's own static zero), written before the fix and failing on d523b9ed with the board's own numbers (wire_rd 15, packets 0,
        kbd_present false after the init), passing after it; test_usbk_filter.c (which wires its own bridge and never calls kbd_input_init) sets the flag in its session start; check_kbd_capture_order.sh
        gained the source rows (the set is the last statement of kbd_input_init, the test precedes the bridge in the poll) with their self-test; the mutants M85-M90 (the test removed, the set removed,
        the flag born set, the set at the top of the init, the test inverted, a bound that lets the attach frame through) are in tests/host/mutate_usbkbd.sh.
    (2) THE READER (KB-17.3, KB-17.4 F38; docs/gate3/s3a_injections.txt's correction). The guest's reset rewinds machine time; the image prints, once per rewind, "[R0449 KS] MACHINE TIME REWOUND
        (reset): t= and the status window restart from here ..." (guest.c:1202) and the status labels t= restart at 5. Gate 3's reader took the last t= as the boot's length (read_s3a.py:234, 235), so
        S3a's boot 1 (t = 5..110, 5..125, 5..45, his two Ctrl-Amiga-Amiga) read as 45 s and INVALID BOOT-NOT-COMPLETED; and Gate 3's note that "the image prints NO event for it" (s3a_injections.txt:127,
        F18, F38) was wrong. The reader now follows the rewinds: a segment is the status lines between two REWOUND lines; a line's T is the time since the boot's start (the sum of the segments before it
        plus its own t= within its segment); the two-minute bound of 17.3's INVALID, I1c's "at least 2 s" and I6's "2 s after the last change" are judged on T, never on the label; the rows print the
        segments and the boot's length. The rewind lines also let the reader check F38's second half, "no reset after the swap", which 17.3's INVALID list ALREADY names ("the swap's log line does not
        name the sheet's diskette, or no reset follows the swap (F36, F38)"): the reader reads it as at least one REWOUND line after the request line of the sheet's diskette (the REWOUND line is
        printed by the loop at its next check, so it may come before the swap's own "inserted" line, as in S3a's first log: lines 252 and 254), else INVALID NO-RESET-AFTER-SWAP. No criterion of 17.3
        is added or changed; the reader had only lacked the signature. THE PROOF: tests/target/inject_s3a.py: the good logs of boot 1 now carry two resets as the board prints them (108 injections, all
        classified as declared; the Gate 3 ones unchanged in what they declare): one, two and three resets PASS; a log truly shorter than two minutes with a rewind INVALID; the pre-init-loss
        signature (present false, wire_rd - 5 * packets = 5) FAIL NOT-PRESENT, I3, I6; no reset after the swap, and the reset before the selection, INVALID NO-RESET-AFTER-SWAP. Their failing runs on
        the head d523b9ed are docs/gate3/base_fail/.
    (3) THE RE-READING of S3a's two real logs by the corrected reader is in docs/gate3_record.txt section 14. The sitting S3a is repeated with the two new images (run sheet updated in place; the
        logs r0573_s3a_f2.log and r0573_s3a_p2.log; one more answer: the Caps Lock light after the restart).
