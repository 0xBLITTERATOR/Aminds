SPEC - R0574 *the USB mouse and joystick end to end* (P5 of Native USB Input): Gate 1's technical specification
================================================================================================================

Status: revision 3 (2026-11-26), NARROWLY REDRAFTED after the blind Gate 2 attempt 2 (PASS WITH CHANGES: docs/gate2/review_2.txt, C-A, C-B and N-1..N-9; the finding-by-finding record is docs/gate1_record.md, "after Gate 2 attempt 2 (2026-11-26)"); revision 2 (after attempt 1, docs/gate2/review_1.txt, C1-C6 and N1-N11) and revision 1 are in git history. DRAFT for his ratification. Texts only: nothing was built, run or verified (the timing lock may be held), nothing was run on the board and none will be by this
  session. Next: his ratification of the ADR texts (ADR-0090 Amendment A4 draft 3 and ADR-0093 Amendment A1 draft 3, docs/adr_0090_a4_draft.txt, docs/adr_0093_a1_draft.txt) and of the named decisions each lists
  BEFORE ANY CODE (ADR-0034 A2.4; Manifest 6.3). Gate 3 is cut from main only after R0573's freeze-merge.
DRAFTED AGAINST R0573's UNMERGED RATIFIED TEXTS at origin/r0573-gate0, head 85b390783b7120e3924d7a1cce171992d0514c18: specs/usb_keyboard.md revision 5 (cited "KB-n.m"), docs/adr_0093_draft.txt draft 5
  (cited "ADR-0093 Dn"), docs/adr_0090_a3_draft.txt draft 5 (cited "A3.n", "K1".."K9", "X1".."X3"), docs/adr_0086_a4_draft.txt draft 4. R0573 is RATIFIED (2026-11-26) but its code is not written: if
  R0573's Gate 3 or 4 changes a clause this text cites, the text is re-read against the change before P5's Gate 3 (a "re-base note" in P5's Gate 3 record; the text is not frozen until R0573 is).
Model in force: Sonnet 5.5 (claude-sonnet-5-5), the Gate 0 decision (R0574_USB_Mouse_Joystick.md "Model"; docs/gate0_research.md 5.5): Sonnet for Gates 0-5. No deviation. No subagent ran. Recorded.
Authority (Manifest 11.1): the Manifest, then the Release Document, then this specification. ADR-0090 (with A1, A2), ADR-0034 (with A2) govern the USB host and the link; R0573's ratified texts govern the wire
  and the K range. Where this file and a ratified text disagree the ratified text wins and this file is fixed. This file proposes amendments (docs/adr_0090_a4_draft.txt, docs/adr_0093_a1_draft.txt); they bind only once ratified.
His decisions that bind it (docs/gate0/risposte.md, verbatim there):
  D1 "a: mai la richiesta (Recommended)" - the Pi never asks the Competition Pro (0079:181C) for its report descriptor, not even at the first boot; the stored 123-byte descriptor is used; ADR-0090 A2.1 rule 2
        gains a NAMED DEVICE; "gli altri joystick come oggi, piu' i byte del descrittore scritti nel log"; "il primo avvio a freddo si prova nella seduta".
  D2 "a: una release (Recommended)" - mouse and joystick together, one sitting (S3b).
  E1 "a: solo Competition Pro (Recommended)" (docs/gate1/risposte.md, 2026-11-26) - only the Competition Pro is driven; every other class 3/0/0 interface is counted and its descriptor bytes go to the log. His ok narrows his Q6 a
        for R0574 only, at the price he accepted: "gli altri joystick arrivano in una release prima della fine della milestone" (registered: R-USB-OTHERPAD, MJ-17).
  and, from before: R0573's D1 a "a: solo tastiera (Recommended)" (mouse and joystick are P5), D2 a (the USB image without DF1-DF3), D3 a (no board-hash boot; P6), D4 a (the Shell diskette); "decisione b" (Circle
  consult-only); Q1-Q10 and N1-N7 as recommended (N4 a: the acceptance requires the joystick); "dobbiamo ridurre al minimo e all'essenziale i run sulla board"; "ok avvia automaticamente e non chiedermi conferma";
  his rule of 2026-11-25 (every foreseen failure of a sitting injected on the PC and shown distinguishable BEFORE an image is delivered).
His question E1 is ANSWERED (docs/gate1/risposte.md: "a: solo Competition Pro (Recommended)", binding); the text is written under it (MJ-7.12). The places that b would have changed are kept in MJ-20.2 as history of the
  choice; they are not open.

Citation forms. "G0 n.m" = docs/gate0_research.md. "KB-n.m", "K1", "A3.n", "ADR-0093 Dn" = R0573's texts named above. "R0568 SPEC n" = releases/R0568_USB_Enumeration/specs/usb_host.md revision 7. "ADR-0090 Dn" and
  "A2.1" = docs/adr/0090-*.md on main. "A2.2 (3)", "A1.2 (n)" = ADR-0034 (docs/adr/0034-*.md on main). HID = HID 1.11 (sha256 206272dacaf01ff34beda038b8ed59abbb02f028394896345c393bc026795d36), PDF page numbers of the
  pinned text layer ref-notes-usb/spectxt/hid1_11.pdf.txt (printed = PDF - 10); HUT = HID Usage Tables 1.7 (sha256 65e85bd8...f5), PDF pages; USB 2.0 = ref-notes-usb/r0566-sources/usb_20.txt; AHRM = the ADCD 2.1 HTML
  cache, node numbers. Line numbers of the code are at main c9c4d50d (this worktree) unless said. The text layers were re-read at THIS Gate 1 for every page cited below as "[re-read]".
Grades: [PRIMARY] a source ADR-0088 S1 makes primary, read at the cited page; [AHRM]; [REPO] this repository at the pin; [OBS] a board observation on record; [HYP] to be read on the board; [INF] an inference of this
  text; [CONV] a convention with its reason (Manifest 7.2, No Magic); [INHERITED] a convention the units already carry with no primary source, named so that nobody reads it as sourced (MJ-19). A statement without a
  grade restates ratified text or his answer. Statements are numbered MJ-<section>.<n>, each testable by the check of section 13 or by the sitting of section 16; none rests on an [EXT] source alone.
No line of Circle, Linux or U-Boot is consulted, copied or paraphrased by this text. WinUAE and vAmiga were not consulted: P5 changes nothing the guest sees (MJ-1.4).

Contents
  1  Scope, and what P5 changes on the Amiga side (nothing)
  2  Files and declared regions
  3  The build option, its refusals, the one input source
  4  The cells: the pad table, the counters; no new wire cell
  5  The K range's second tenant (list changes only) and the units that join it
  6  The mouse path: the class request, mount, the report, the unit's duties, unmount
  7  The joystick path: the named device, the stored descriptor, the pad pipe, the report, unmount
  8  The wire's three tenants: the arm test per kind, the room tests, the shared stage and publisher, DEAD
  9  The descriptor dump in the log (every other class 3/0/0 interface)
  10 Core 0: the pad table, the drain (unchanged)
  11 Identity, structure and rule L; the frozen checks amended where they live
  12 Reporting: the records, the counters, the identities the reader checks
  13 The host tests, the mutants
  14 Acceptance AT-1..AT-9
  15 The hypotheses HP1-HP10
  16 The sitting S3b and every foreseen failure
  17 The register
  18 Gate 3's order of work, the corrections owed to R0573's text, and the readings Gate 3 owes
  19 The inherited conventions, named
  20 Open points


1. SCOPE, AND WHAT P5 CHANGES ON THE AMIGA SIDE (NOTHING)
---------------------------------------------------------

MJ-1.1  R0574 carries a USB BOOT MOUSE (interface class 3, subclass 1, protocol 2) and the SPEEDLINK COMPETITION PRO EXTRA USB joystick (0079:181C, interface class 3/0/0) on the Pi's own USB, behind the internal
        hub (R0568), to the guest: the mouse converter (am_mouse_report) and the pad's report decoder (am_pad_report) run on core 3 as the virtual keyboard MCU's pointing and switch halves, their frames cross to core 0
        on R0573's virtual wire, the same packetizer and the same SEQ stream, and core 0 drains them into the existing bridge. [Roadmap v2.4 9B, P5's row; ADR-0034 A2.2 (3), A2.4; his D2 a]
MJ-1.2  Out of scope: the keyboard (R0573); the default switch and the acceptance on the shipped image (P6); the board-hash image and the Oracle with the wire (P6, R0573 KB-12.8); the USB+drives pair (P6); removal of
        the RP2040 path; non-boot mice and pointing devices (the receiver 3151:4011's interfaces if1 and if2 are class 3/0/0 non-boot interfaces that delivered 0 reports at S2b [OBS s2b_record.md; G0 0.2]); a joystick other than the Competition Pro (his E1 a, answered: MJ-7.12; owed by a later release, R-USB-OTHERPAD); analogue sticks beyond the units' quarter-travel rule; the mouse's resolution beyond the CPI convention; a second mouse or
        pad's separate state (R-USB-PTR-MULTI); USB 3, interrupts, the GIC.
        [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01: under AMINDS_USB_PAD "a joystick other than the Competition Pro" leaves this list (every standard USB HID joystick or gamepad is driven by R0576) and the pads' part of R-USB-PTR-MULTI is closed; a second mouse and non-boot mice stay out of scope. (R0576 SPEC OP-13.2; OP-13.1) The text above is left as it was written.]
MJ-1.3  Nothing is edited in: src/machine/, include/aminds/, reference/, the Oracle, the Frozen Reference, src/hal/am_input_bridge.c, the packet frame and codes, the TEN units' sources (the six of R0573 plus
        am_mouse_report, am_pad_report, am_hid_descriptor, am_pad_quirk, none edited: ADR-0034 A2.2 (3) "No unit, no constant, no type changes"), the firmware, any default image, the Amiga-side port
        convention (AM_PTR_PORT 0 = JOY0DAT = J12 mouse, AM_SW_PORT 1 = JOY1DAT = J11 joystick) and the CIA fire-bit resolution (R0471, inherited). [REPO include/aminds/am_pointing_model.h]
MJ-1.4  WHAT IS SHOWN, NOT HOPED, ABOUT THE AMIGA SIDE (Gate 0's sweep, G0 1.1-1.4, 55 AHRM nodes dispositioned; re-read here only where a claim below rests on it):
        (a) the quadrature counters increment for movement to the right and "down" (toward the user) [AHRM node017F: "The counters increment when the mouse is moved to the right or 'down' (toward you)"; node010A];
        (b) HID's X increases from left to right and Y from far to near [PRIMARY HUT 1.7 4.2, PDF p.39, text layer lines 1373-1375, re-read]; so the IDENTITY mapping (a positive HID dx is a positive PTR_DX; a positive HID dy is
            a positive PTR_DY, no inversion) agrees with (a) from two primary sources [INF from (a) and (b)]; this also gives the joystick's axes: the LOW Y value is far, forward (am_pad_report.c:104-120, :180-190) [REPO];
        (c) digital joysticks close switches that read 0, fire on CIAAPRA bits 6/7 [AHRM node0183, node012E]; the project's pin mapping (A1.2 (5)): SW_STATE bits 0-3 pins 1-4, bit 4 pin 6, bit 5 pin 9; PTR_BTN bit0 pin 6,
            bit1 pin 9, bit2 pin 5 [AHRM node017D Table 8-1, node018B] - ratified, not reopened. The one AHRM dissent (node010C's prose on which fire bit belongs to which port) is inherited as RESOLVED at R0471 (five
            witnesses; src/machine/am_pointing_model.c:229-230) [REPO]. P5 changes none of it.
MJ-1.5  The guest receives from core 3 THE SAME PACKETS the RP2040 sends for the same HID reports, in the same order (ADR-0034 D2, A2.2 (3)): MJ-6 and MJ-7 are written from main.c:296-420, 440-476 and :200-262
        [REPO firmware/rp2040/src/main.c] and every deviation from it is named as a deviation (MJ-6.6, MJ-7.9, MJ-8.7).


2. FILES AND DECLARED REGIONS (rule 3)
--------------------------------------

New, built only with AMINDS_USB_PTR=ON:
  src/hal/rpi4/usb_ptr.c          the glue (sections 6-8): the eight extern entry points usbh_ptr_init, usbh_ptr_mount, usbh_ptr_unmount, usbh_ptr_report, usbh_ptr_dead, usbh_ptr_arm_ok, usbh_ptr_hold_poll,
                                  usbh_ptr_tick; ONE static callback usbh_ptr_cb_mout; static helpers. Every extern function of the file is named usbh_ptr_*.
Edited, every added line under #ifdef AM_CORES_USB_PTR (C) or inside if(AMINDS_USB_PTR) (CMake), no line removed and none changed but the named exception (the publisher's body and the keyboard's four publish sites in usb_kbd.c, MJ-8.3, MJ-18.2; the #else text of those lines is R0573's unchanged):
  src/hal/rpi4/usb_cells.h        the cell ptt and the stat words pt[29] (section 4); the sizeof assertion of the block conditional on the macro; the note subjects PTT, PTRPROTO, PTSTAGE, the record type RDESC, the HID
                                  kind NAMED and the DEAD why PTR, each APPENDED to its enum
  src/hal/rpi4/usb_host.h         the pipe record's kind field pk (0 none, 1 mouse, 2 pad); the declarations of the eight entry points; the state's tick fields
  src/hal/rpi4/usb_enum.c         E18's condition gains class {3,1,2} (MJ-6.1); the named skip at E15 (MJ-7.2) and its HID record kind; the descriptor dump after the HID LEN record (MJ-9); the pad pipe's
                                  classification at E16 (MJ-7.4); the mount call at E16 (usbh_ptr_mount, before the arms); the unmount call on the removal path and on a pipe's disarm; the report dispatch in usbh_pipe_event
                                  (a pk != 0 pipe goes to usbh_ptr_report, as a kbd == 1 pipe goes to usbh_kbd_report); the three arm sites (E16's loop, the CC_MISSED re-arm, the J_EPRESET re-arm) route pk != 0 pipes through usbh_ptr_arm_ok
  src/hal/rpi4/usb_worker.c       usbh_ptr_init's call after usbh_kbd_init, the call of usbh_ptr_hold_poll and usbh_ptr_tick in usbh_worker_step (where: MJ-8.4, Gate 2 attempt 2, N-1), usbh_dead's call of usbh_ptr_dead (MJ-8.8), the glue's state in usbh_state
  src/hal/rpi4/usb_kbd.c          R0573's file, EDITED (Gate 2 attempt 1, C3), every changed or added line under #ifdef AM_CORES_USB_PTR, the #else text being R0573's unchanged (T-ID: with the option OFF the file compiles to R0573's
                                  object, the OFF keyboard image stays cmp-identical): the publisher's body and signature (it returns the published and the dropped frame counts and no longer counts or resyncs: MJ-8.3), the
                                  four keyboard entry points' publish sites (kb_fr, kb_drop and the unit resync move there from the publisher), the extern linkage of usbh_kbd_publish, and the two new extern helpers
                                  usbh_kbd_free and usbh_kbd_stage_guard. THIS IS THE ONE FILE WHERE A LINE IS CHANGED AND NOT ONLY ADDED (the publisher's body). The declarations of the three go in the header where R0573
                                  declares its entry points (usb_host.h, already in this list; if R0573 places them in another header, that header joins this list at Gate 3).
  src/hal/rpi4/usb_boot.c, usb_boot.h   core 0: the pad table built before B8's store-release of ctl.start, beside R0573's tables (MJ-10.1); the status field's " pt:" and " pd:" tokens (MJ-12.3); the record printer's
                                  RDESC case, the NAMED kind, three note names and one why name (MJ-12.1)
  src/hal/rpi4/main.c             NONE expected IF R0573's capture block copies the whole stat snapshot, one hunk (the pt and pd words in the same block) if it copies the kb words one by one (MJ-12.3); Gate 3 reads it (MJ-18.3 (c))
  src/hal/rpi4/kbd_input.c        NONE (the drain is the same loop, R0573 KB-10.2)
  src/hal/rpi4/CMakeLists.txt     the option, R0574-1, the sources and their flags (MJ-3.8), the banner token
  CMakeLists.txt (root)           R0574's test block appended after R0573's, the verify DEPENDS line
  tests/                          check_usb_worker.sh and usb_worker_scan.py (the K lists, A4.2), check_cck_structure's callers as MJ-11, check_component_observation.sh and the three drain checks (re-run, no edit expected)
  tools/                          check_rpi4_driver_syntax.sh and check_rpi4_boot_image.sh (the new object; the banner token)
  releases/R0566_USB_Sources_And_Move/tests/host/check_usbhid_move.sh   row M6 amended by name (MJ-11.6)
  releases/R0568_USB_Enumeration/tests/host/check_usbh_refusals.sh        the row R0574-1 (MJ-11.7)
  docs/adr/0090 (A4), 0093 (A1), 0034 (A2.4 annotations), packet_contract_rp2040_pi.md (section 3's last paragraph: the Amends of the ADR drafts); NATIVE_USB_INPUT_MILESTONE_STATE.md; CLAUDE.md item 1's table.
Not edited (T-ID proves it for the OFF images): src/machine/, include/aminds/, reference/, src/hal/am_input_bridge.c, src/hal/usbhid/ (all ten units), the firmware.
Shared with R0573 (so P5 is NOT disjoint: it is sequenced after, G0 5.2): usb_cells.h, usb_host.h, usb_enum.c, usb_worker.c, usb_boot.c, the CMakeLists, check_usb_worker.sh, usb_worker_scan.py, check_usbhid_move.sh, the status line.
Shared with R0572 (open, Gate 4, not in main): the root CMakeLists.txt verify DEPENDS line, tests/check_component_observation.sh, tests/r0542_frozen_view.py, tools/check_rpi4_boot_image.sh, the neighbourhood of the
  AMINDS_USB_HOST block, the state files, CLAUDE.md's table. Integration order (CONCURRENT_RELEASE_PROTOCOL rule 4): R0572 -> R0573 -> R0574, serial, the full suite after each merge. Gate 3 re-reads every cited line at
  its base and records each shift (MJ-18.1).


3. THE BUILD OPTION, ITS REFUSALS, THE ONE INPUT SOURCE
-------------------------------------------------------

MJ-3.1  AMINDS_USB_PTR (CMake option, default OFF) defines AM_CORES_USB_PTR=1; the macro begins AM_CORES so that tests/r0542_frozen_view.py resolves it OFF in the files it views (R0573 KB-3.1's reason, the
        same mechanism). [CONV]
MJ-3.2  R0574-1 (FATAL_ERROR, in the file's form, naming the fix): AMINDS_USB_PTR=ON without AMINDS_USB_KBD=ON is refused - the mouse and the pad use R0573's wire, packetizer and stage, which exist only with the keyboard
        option; AMINDS_USB_KBD itself needs AMINDS_USB_HOST (R0573-1), so AMINDS_USB_PTR needs both. [CONV]
MJ-3.3  The inherited refusals stand unchanged: R0568-1, -2, -3, -4, -5; R0568-6 as R0573 lifted it (for AMINDS_USB_KBD, hence for the PTR image); R0572-1 and the computed default of AMINDS_EXT_DRIVES; R0573-1.
        No refusal is added for the drives (they are refused through USB_HOST). The board-hash image and the Oracle are P6's (his R0573 D3 a; R0573 KB-3.4, KB-12.8). [his D2 a at R0573]
MJ-3.4  ONE INPUT SOURCE (ADR-0034 A2, A5): with AMINDS_USB_PTR the guest's pointing and switch events come from the wire and from nowhere else; the RP2040's UART RX is not read by the guest path (R0573 KB-3.6,
        which already holds with AMINDS_USB_KBD: the wire body of kbd_input_poll has no reference to uart0_getc_nb). The Pico stays plugged and powered, with nothing attached and is never reflashed. [R0573 KB-1.6]
MJ-3.5  The banner token " usb-ptr=on" follows " usb-kbd=on" and precedes " disk=" (ADR-0090 D2.4's slot). `message(STATUS "R0574 usb ptr: ON")` is the build scripts' witness. [CONV]
MJ-3.6  With the option OFF every image is byte-identical to the same image built from the base B (the commit Gate 3 is cut from, after R0573's merge): F, H, the bootstrap default, R0567's probe image, the core-0
        probe image, the USB-host image AND THE R0573 KEYBOARD IMAGE (F + USB_HOST + USB_KBD), kernel8.img and the ELF, cmp, by R0566's differential method as R0568 SPEC 9 applied it; no ELF without the option holds a
        symbol of the pointing wire (usbh_ptr_*, the ptt cell, g_usb_cells' ptt member) (T-ID, MJ-11.1). [U8; "Default images byte-identical until P6"]
MJ-3.7  With the option ON the images that change are exactly the candidates: F + USB_HOST + USB_KBD + USB_PTR, and the same with AMINDS_CORE0_PROBE. The keyboard-only image does not change (the cells' extension, the
        stat words and every edit are under the macro, MJ-4.1). [T-ID] On the candidate (the macro ON) the keyboard's machine code is NOT R0573's: the publisher change (MJ-8.3) is under the macro. That it preserves the keyboard's behaviour is a TEST, not an assertion: R0573's T-KBD and T-CELLS are re-run on the candidate with the keyboard-only expectations unchanged (MJ-13.1, MJ-8.3 (6)).
MJ-3.8  Sources and flags under if(AMINDS_USB_PTR): usb_ptr.c; ../usbhid/am_mouse_report.c and am_pad_report.c (the two unit objects joining the K range) take the worker's compile options -fno-lto,
        -mno-outline-atomics, -fno-jump-tables, -fno-tree-switch-conversion, -fno-tree-loop-distribute-patterns and -fno-optimize-sibling-calls (R0573 KB-3.10's list, unchanged); ../usbhid/am_hid_descriptor.c and
        am_pad_quirk.c (CORE 0's: the walk and the stored descriptor) take the default flags. A K1 or K2 finding is resolved by a flag or a ratified clause, never by an edit of a unit (R0573 KB-3.10, KB-19.3).
        Which units run where: core 3 (the K range): am_hid_report, am_kbd_state, am_packetizer, am_hid_mount (R0573), am_mouse_report, am_pad_report (P5); core 0 only: am_keymap, am_hostmap (R0573), am_hid_descriptor,
        am_pad_quirk (P5); am_pad_quirk's 123-byte const table is .rodata and stays on core 0 (K4's reason; MJ-5.6). [REPO CMakeLists.txt; CONV]
        [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01: under AMINDS_USB_PAD am_hid_descriptor.c (unedited) and src/hal/rpi4/am_hid_select.c take the worker's compile options and run on core 3 in the K range; am_pad_quirk.c alone stays core 0's, with the default flags. (R0576 SPEC OP-13.2; OP-3.6, section 14) The text above is left as it was written.]


4. THE CELLS: THE PAD TABLE, THE COUNTERS; NO NEW WIRE CELL
-----------------------------------------------------------

MJ-4.1  P5 adds NO wire cell: the mouse and the pad write R0573's kbw (the ring), read R0573's kbr.rd and use R0573's packetizer and stage; the wire has three TENANTS and one producer (core 3), one consumer
        (core 0). The keyboard's cells, the ring size (512), the 16-byte drain bound and the frame discipline are R0573's, unchanged (KB-4.1-4.4, KB-10.2). [CONV: the packet contract's frame is one stream, one SEQ]
MJ-4.2  Under AM_CORES_USB_PTR usb_cells_t gains ONE cell after kbt (offsets and sizes _Static_assert'ed; without the macro the block is as R0573 or R0568 left it):
          ptt  at 10,368, 128 bytes: writer core 0 BEFORE ctl.start, reader core 3: magic (uint32) at 0, state (uint32) at 4, vid (uint16) at 8, pid (uint16) at 10, maplen (uint32) at 12, map[64] (the bytes of an
               am_pad_map_t, 8-aligned) at 16, reserved to 128;
        the block is 10,496 bytes. The cell is 128-byte aligned, a multiple of 128 bytes, ONE (writer, reader) pair, no other object on its lines. [ADR-0075 D5 as ADR-0090 D6.4 and R0573 KB-4.1 amend it; CONV]
        [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01: under AMINDS_USB_PAD ptt is no longer the only source of a pad map: it remains the named device's (the template of its slot); every other driven pad's map comes from the walk on core 3. The cell is unchanged. (R0576 SPEC OP-13.2; OP-6.5) The text above is left as it was written.]
MJ-4.3  ptt.magic is 0x50545431 ("PTT1"), stored with stlr by core 0 AFTER state, vid, pid, maplen and map and BEFORE the store-release of ctl.start (R0573 KB-10.1's place; kbt's pattern, KB-4.5). If it is not
        0x50545431 at usbh_ptr_init the PAD is DISABLED: one note record (what=ptt, n = the value read), pd_map = 0, no pad pipe is classified, the named skip is NOT consulted (MJ-7.2), and the mouse is unaffected.
        Reason: an unwritten cell reads as zeros: a zeroed map has ok == false, and a zero VID:PID would name no device, but the explicit magic makes the disabled state visible (a note), as kbt's does. [CONV; No Magic:
        the constant has this reason] A wrong kbt magic (R0573's cell) disables the keyboard glue and, with it, the mouse and the pad (MJ-8.1: the packetizer, the stage and the cell pointers live in usbh_kbd_init), so a bad kbt costs the three tenants alike; FP15 covers ptt only and a bad kbt is R0573's note (what=kbt) and R0573's failure mode [Gate 2 attempt 1, N2].
MJ-4.4  ptt.state: 1 = core 0's walk of the stored descriptor succeeded and map holds the result; 2 = the walk returned false (a defect of the build, not of a device: the stored descriptor is the project's own).
        ptt.vid and ptt.pid are written by core 0 from the constants AM_PAD_QUIRK_CPRO_VID and AM_PAD_QUIRK_CPRO_PID of am_pad_quirk.h (0x0079, 0x181C) and are THE ONLY copy of the named identity that the worker's
        range reads: the worker range includes no project header (U4) and spells no VID:PID literal; the identity has ONE source, am_pad_quirk.h. [REPO am_pad_quirk.h:26-27; CONV]
MJ-4.5  ptt.maplen is sizeof(am_pad_map_t) as core 0 compiled it; core 3 compares it with its own sizeof (the same header, am_hid_descriptor.h) and on a difference disables the pad exactly as a wrong magic does
        (note what=ptt, n = 0xFFFF0000 | maplen). Reason: the cell carries bytes of a struct two translation units must agree on; the comparison turns a layout drift into a note instead of a misread map. sizeof(am_pad_map_t)
        is 48 by hand count (ok, report_id; hat field 4 bytes; hat_logical_min/max; two button fields; axis_x 4 bytes + x_logical_min/max; axis_y 4 bytes + y_logical_min/max [INF from am_hid_descriptor.h:84-111, arithmetic]);
        a _Static_assert in usb_ptr.c requires sizeof(am_pad_map_t) <= 64 (the map[] size) and Gate 3 reads the real value. [INF; CONV]
        [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01: under AMINDS_USB_PAD the check stands for ptt, which remains the named device's map source only (MJ-4.2's note); the other pads' maps come from the walk. (R0576 SPEC OP-13.2; OP-6.5) The text above is left as it was written.]
MJ-4.6  The map is copied into the cell and out of it BYTE BY BYTE through unsigned char, never by assignment of the struct through the cell's array (aliasing) and never by memcpy: core 0's copy may use memcpy; core
        3's copy is a bounded byte loop (-fno-tree-loop-distribute-patterns keeps it a loop, K5). [CONV]
MJ-4.7  stat gains pt[29] (uint32, 116 bytes of the 208 reserved bytes R0573 leaves: 292 - 84; the member's size stays 384; offsets _Static_assert'ed), published through the same seqlock as every other counter; the
        index list is MJ-12.2. [CONV]
MJ-4.8  usbh_state gains the glue's state (section 6-8): one am_mouse_report_t, two am_hid_mount_t (the mouse tracker and the pad tracker: R0573's mount type, a second and third instance, as firmware main.c:50-62
        keeps three), one am_pad_map_t (the pad's map copied from ptt at init), the pad's last switch word, the tick's next-floor and next-status deadlines and periods, the stored callback pointer, the mouse unit's copy buffer
        (8 bytes) and the pad's (64 bytes) as automatic variables NOT state (MJ-6.3, MJ-7.7), about 210 bytes, the mouse's pending slot (8 bytes and its length, MJ-8.10) included; sizeof(usbh_state_t) % 128 == 0 stays (ADR-0090 D6.3; Gate 3 pads it). The R0573 stage (128 bytes), packetizer
        and cell pointers are SHARED, not duplicated. [CONV]
        [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01: under AMINDS_USB_PAD usbh_state also gains the source and projection buffers (1,024 bytes each), the pad pool (8 slots of 52 bytes, 416 bytes; the one pad map becomes the named device's template) and the glue's words (combined word, last sent, dirty flag, pad count), about 2.5 KB; sizeof(usbh_state_t) % 128 == 0 stays. (R0576 SPEC OP-13.2; OP-6.5) The text above is left as it was written.]
MJ-4.9  usb_ptr.o and the two unit objects define no .data, .bss or .rodata (K4); all state lives in usbh_state. [A3.1 K4 as extended by A4.2]


5. THE K RANGE'S SECOND TENANT (LIST CHANGES ONLY) AND THE UNITS THAT JOIN IT
-----------------------------------------------------------------------------

MJ-5.1  THE QUESTION GATE 0 NAMED (G0 5.5 (2); the milestone's escalation trigger): is the mouse and pad's entry into the K range a change of R0573's rule set's LIST (more entries in closed lists) or of its CONTRACT (a new
        rule, a relaxed rule, a new exception, a third range)? This text's answer is: A LIST CHANGE ONLY. Every K rule keeps its meaning word for word; each one's list grows by the entries below and by nothing else.
        The test the text applies to itself, by reading the units' sources (not by hope; R0573's review_1 B1 found the draft rules FAILED on the unmodified units): the three new K-range objects are written out in
        MJ-5.2-5.5 and each rule is checked against them. A rule the unedited units could not satisfy would be the escalation trigger; none was found (G0 and this Gate 1, MJ-5.8). [INF; CONV]
MJ-5.2  THE ENTRY POINTS. The worker's range ends at a direct call to any function named usbh_ptr_* and defined in usb_ptr.c, as it ends at the eight usbh_kbd_* of A3.1; the K range is the closure of the SIXTEEN entry
        points (R0573's eight and P5's eight) over direct branches and over K3's indirect targets. P5's eight: usbh_ptr_init, usbh_ptr_mount, usbh_ptr_unmount, usbh_ptr_report, usbh_ptr_dead, usbh_ptr_arm_ok, usbh_ptr_hold_poll, usbh_ptr_tick.
        Objects of the K range after P5: usb_kbd.o, usb_ptr.o, am_hid_report.o, am_kbd_state.o, am_packetizer.o, am_hid_mount.o (R0573's five), am_mouse_report.o, am_pad_report.o (P5's three: usb_ptr.o and the two
        units), and ONE FUNCTION of am_keymap.o (R0573's exception, unchanged). am_hid_descriptor.o, am_pad_quirk.o, am_keymap.o (but the one function) and am_hostmap.o are linked and are CORE 0's: any function of theirs
        reachable from either range is a K1 failure. [A4.2] THE THREE EXTERN HELPERS OF usb_kbd.c (Gate 2 attempt 1, C2; MJ-8.3): usbh_kbd_publish (made extern), usbh_kbd_free and usbh_kbd_stage_guard (new) are extern functions of usb_kbd.o named usbh_kbd_*, IN the K range (callees of the keyboard's entry points and of usb_ptr.o) and NOT entry points: the worker's range calls the sixteen entry points only and never these three. No K rule changes by their linkage.
        [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01: under AMINDS_USB_PAD am_hid_descriptor.o JOINS the K range and am_hid_select.o is in it (am_pad_quirk.o stays core 0's); the entry points are SEVENTEEN (usbh_ptr_pad_walk, the ninth of usb_ptr.c). (R0576 SPEC OP-13.2; section 14) The text above is left as it was written.]
MJ-5.3  K1 (closed call graph): the list of targets gains the functions of usb_ptr.o, am_mouse_report.o and am_pad_report.o. The CLOSED LIST OF SIX WORKER FUNCTIONS (usbh_log, usbh_job_push, usbh_job_queued,
        usbh_pipe_arm, usbh_buf8, usbh_dead) is UNCHANGED: usb_ptr.o calls usbh_log (the notes PTT, PTRPROTO, PTSTAGE), usbh_pipe_arm (the arm test), usbh_buf8 (the report copy), usbh_dead (the stage guard) and no other
        worker function; it calls no clock and no usbh_hw_ accessor (the tick receives `now` from the worker as an argument, MJ-6.5). It calls three functions of usb_kbd.o (the publisher, the free-space helper and the stage-guard helper, MJ-8.3), which are in the range. K1 names, beside "a function of am_keymap.o other than the exception", "a function of am_hid_descriptor.o or of am_pad_quirk.o": a call to either is a failure. The restriction
        on usbh_dead generalises: it is called ONLY from the extern entry points that run units and publish (usbh_kbd_mount, usbh_kbd_unmount, usbh_kbd_report; usbh_ptr_mount, usbh_ptr_unmount, usbh_ptr_report,
        usbh_ptr_tick, usbh_ptr_hold_poll), never from a callback, never from usbh_kbd_dead's or usbh_ptr_dead's closure (the premise of K8's acyclicity). No memset, memcpy or compiler helper is reached.
MJ-5.4  K2 (indirect transfers): blr/br xN appear only inside the unit objects at fixed LITERAL totals per function. P5's units: am_mouse_report_feed holds THREE calls through the pointer `out` (BTN, DX, DY:
        am_mouse_report.c:109, :121, :124 at c9c4d50d [REPO]), am_mouse_report_floor holds ONE (:139), am_pad_report_to_sw holds NONE (it has no function pointer: am_pad_report.c, read in full), usb_ptr.o holds none. The
        literal counts are read at Gate 3 from the compiled objects (one per call site through a pointer) and written into the check as R0573's are; the rule is "calls through pointers", not "blr", and
        -fno-optimize-sibling-calls keeps the last call of feed and of floor (both in tail position in the source) a blr (K5), the rule counting both forms in any case. [REPO; K2]
MJ-5.5  K3 (callback closure): the function addresses formed in the K range are exactly FIVE: R0573's four usbh_kbd_cb_* statics, formed in usbh_kbd_init, and the ONE static usbh_ptr_cb_mout, formed in usbh_ptr_init
        and nowhere else. A3.1's K3 SENTENCE is re-worded (the one K rule whose words, not only a list, change; the property it proves is unchanged: every indirect target is a glue static, formed once at init, loaded elsewhere): "EXACTLY FOUR ... formed in usbh_kbd_init and nowhere else" becomes "EXACTLY FIVE ...: the four usbh_kbd_cb_* statics formed in usbh_kbd_init and usbh_ptr_cb_mout formed in usbh_ptr_init, and nowhere else" (A4.2's K3 line states the same). usbh_ptr_init STORES it in usbh_state; usbh_ptr_report, usbh_ptr_tick, usbh_ptr_hold_poll and usbh_ptr_mount LOAD it (R0573 review_1 C1's lesson: a report path that passes the callback must not form its address).
        The mouse converter's callback type is (void *ctx, uint8_t type, uint8_t arg) [REPO am_mouse_report.h:73]. The pad needs none: usbh_ptr_report calls am_pad_report_to_sw (a pure function) and itself builds the
        am_kbd_out_t and calls am_packetizer_send; the unit objects form no address. K4 (no static storage), K5 (flags) and K6 (the union) extend to the three new objects. K7 (addresses formed): usb_ptr.c reaches the cells
        and the state through the pointers usbh_kbd_init/usbh_ptr_init stored in usbh_state; no new .rodata adrp appears; the exception of R0573's X1-X3 is unchanged and not extended. [A4.2]
MJ-5.6  K4's reason for keeping am_pad_quirk.o and am_hid_descriptor.o OFF core 3: am_pad_quirk.c's 123-byte table is a .rodata object (am_pad_quirk.c:12-20 [REPO]) and the walk is a loop with switch statements
        (am_hid_descriptor.c:204-240); neither is needed on core 3, because core 0 walks the stored descriptor ONCE at init and publishes the 48-byte map (MJ-4.2, MJ-10.1). This is R0573's own method for the
        keymap (core 0 builds, core 3 reads behind a magic), applied to a second table; no exception is added.
        [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01: under AMINDS_USB_PAD the reason no longer holds for am_hid_descriptor.o: the walk is needed on core 3 and joins the K range (a list change, the case A4.2's closing paragraph names); am_pad_quirk.o stays core 0's. (R0576 SPEC OP-13.2; section 14) The text above is left as it was written.]
MJ-5.7  K8 (stack): the graph the check builds gains these nodes and edges: usbh_ptr_report -> am_mouse_report_feed -> {usbh_ptr_cb_mout} -> am_packetizer_send -> {usbh_kbd_cb_tx}; usbh_ptr_tick ->
        am_mouse_report_floor -> {usbh_ptr_cb_mout} -> ...; usbh_ptr_report -> am_pad_report_to_sw (a leaf; read_bits, hat_to_switches, axis_value and axis_to_switches are statics of it) and usbh_ptr_report ->
        am_packetizer_send -> {usbh_kbd_cb_tx}; usbh_ptr_hold_poll -> am_mouse_report_feed -> {usbh_ptr_cb_mout} -> ... (the parked report's feed, MJ-8.10); usbh_ptr_mount/unmount -> am_hid_mount_add/remove, am_mouse_report_init, am_packetizer_send; every extern entry point of usb_ptr.o -> usbh_kbd_publish, usbh_kbd_free, usbh_kbd_stage_guard (leaves of the glue: they call no function of the K range but those of usb_kbd.o's own statics). The table of literal targets gains: am_mouse_report_feed -> {usbh_ptr_cb_mout};
        am_mouse_report_floor -> {usbh_ptr_cb_mout} (pinned by T-PTR's tagging fakes: the three call sites of feed reach only cb_mout). The graph must stay ACYCLIC: usbh_ptr_cb_mout calls only am_packetizer_send,
        never usbh_ptr_*; the bound stays 4,096 and the heaviest path is expected to remain the keyboard's (the mouse and pad chains are shorter: no nested emit); Gate 3 reads the frames. [A4.2]
MJ-5.8  WHAT THE UNEDITED UNITS DO, read at c9c4d50d (so that no rule is asserted of code that was not read): am_mouse_report.c (140 lines): no static or global object, no switch, no table, no call but the three
        and one pointer calls; one signed division by a variable (convert, :55-70), which aarch64 compiles to sdiv (no helper call) [INF]. am_pad_report.c (206 lines): statics read_bits, hat_to_switches (a switch with
        eight cases and a default: -fno-jump-tables and -fno-tree-switch-conversion, K5, keep it compares), axis_value, axis_to_switches; no function pointer, no external call, no string, no table. The struct am_pad_map_t
        is passed by pointer (const). am_hid_mount.c (R0573's unit) is instantiated twice more, as data. The one thing a compiler could do that K1 would catch is a struct clear or copy turned into memset/memcpy (K5's
        -fno-tree-loop-distribute-patterns covers loops, not an inlined struct initialisation): Gate 3 reads the objects (MJ-18.3 (a)); a finding is a flag or a ratified clause, never an edit of a unit. [REPO; INF]
MJ-5.9  K9 (self-test): one planted mutant per delta, each failing its named rule and no other unless the set is named: MK1e a bl to am_hid_descriptor_walk from usb_ptr.o ({K1}); MK1f a bl to am_pad_quirk_cpro from
        usb_ptr.o ({K1}); MK1g usbh_dead called from usbh_ptr_dead's closure ({K1, K8}: the restriction and the cycle); MK2d a blr in usb_ptr.o ({K2}); MK2e am_mouse_report_feed's indirect count changed ({K2}); MK3c a sixth
        function address formed ({K3}); MK3d usbh_ptr_cb_mout's address formed in usbh_ptr_report instead of loaded ({K3}); MK4b a .rodata section in am_pad_report.o ({K4}); MK5b one mutant per flag and per new object
        ({K5}); MK6b an msr in usb_ptr.o ({K6}); MK7e an adrp of g_mbox in usb_ptr.o ({K7}); MK8c an inflated frame in usbh_ptr_report ({K8}); MK8d a cycle, usbh_ptr_cb_mout calling usbh_ptr_report ({K8}); MK8e a cycle through the new node, usbh_ptr_cb_mout calling usbh_ptr_hold_poll ({K8}) (FOURTEEN deltas' mutants). The retained
        U1-U12 and MK1-MK8d mutants of R0573 run unchanged. [A4.2]


6. THE MOUSE PATH
-----------------

MJ-6.1  THE CLASS REQUEST. After E14 (SET_CONFIGURATION) and E15 (the report descriptors) and BEFORE E16 arms any pipe, for each pipe that E16 would arm (usbh_pipe_t with dci != 0 and hid != 0) with cls == {3, 1, 2}
        the enumeration job sends step E18, SET_PROTOCOL(boot), on that interface (bmRequestType 0x21, bRequest 0x0B, wValue 0, wIndex = the interface number, wLength 0: R0573 KB-7.3's request, encoded by the encoders
        R0573 adds; P5 needs no new encoder: SET_REPORT's OUT stage is the keyboard LED's, and a mouse and a pad send no output report). R0573's E18 loop condition (cls == {3,1,1}) gains the class {3,1,2} under
        AM_CORES_USB_PTR; E17 (SET_IDLE) stays for {3,1,1} ONLY. [PRIMARY HID 7.2.6, PDF p.64 (re-read): "When initialized, all devices default to report protocol. However the host should not make any assumptions about
        the device's state and should set the desired protocol whenever initializing a device"; "This request is supported by devices in the boot subclass"; Appendix G, PRINTED p.78 = PDF p.88 (re-read; G0 cited "PDF
        p.78", which is the printed number: corrected here): Boot Mouse, Set Protocol "Required"; Appendix B.2, PDF p.71 (re-read): the boot layout.] THE RP2040 COMMENT IS WRONG (firmware main.c:324-332 says the mouse "is
        ALREADY in boot protocol ... this call confirms a state"): HID 7.2.6 says the opposite and F.5 (PDF p.85, re-read) "By default, the device comes up in non-boot mode"; the RP2040 works because TinyUSB sends the request
        itself (hid_host.c:536-600 [EXT]). P3 (the Pi stack) sends none, so S2b's 802 reports of the wired Logitech 046d:c05a were received in the device's default protocol [INF HID 7.2.6; the log records no report bytes] and
        counted only. [G0 1.5] WHERE THE SKIP SITS IN THE JOB (Gate 2 attempt 1, N3): R0573's loop sends, per candidate interface, E17 then E18 as one sequence (KB-7.1); for a {3,1,2} interface the job goes from the completion of E15 (or of the previous interface's E18) straight to E18, E17 being skipped by the loop condition (E17's condition stays {3,1,1}); the next interface or E16 follows E18's completion as R0573's. Gate 3 writes the exact lines (MJ-18.3 (f)).
MJ-6.2  NO SET_IDLE for a mouse. HID 7.2.4, PDF p.63 (re-read): "The recommended default idle rate (rate when the device is initialized) is 500 milliseconds for keyboards (delay before first repeat rate) and infinity for
        joysticks and mice"; the glossary (PDF p.91): "Most devices only report new events and therefore default to an idle rate of infinity"; Appendix G (printed p.78): Boot Mouse Set Idle "Optional", so a boot mouse
        may STALL it. The mouse needs no idle rate: the converter consumes displacement and button words, never repeats, and the floor of MJ-6.5 states the button word on its own clock. Not sending an optional request
        that a device may refuse is the smaller change. [PRIMARY; CONV]
MJ-6.3  E18's outcomes for a mouse follow R0573 KB-7.5's E18 rule word for word, with the mouse's names: (a) CC_SUCCESS: the pipe record's pk becomes 1 and pt_prot_ok++; (b) STALL (handled BEFORE usbh_ctl_result_retry is
        consulted, because that function returns -1 for a STALL: its test is `cc != CC_STALL && C.try_ == 0u`, usb_enum.c:652 inside usbh_ctl_result_retry :644-659 [REPO], as E15 and R0573's E18 do): the interface is NOT
        driven as a boot mouse (a boot mouse "shall support" Set_Protocol: Appendix G "Required"): logged (pt_prot_stall++) with a HID record USBH_HID_SKIP and the note what=ptrproto n = the interface number; pk stays 0; the
        interface's reports are counted (xfer) and not decoded; the device is kept; pt_skip++; (c) any other completion code takes usbh_ctl_result_retry's existing rule (one retry with the err record of step 18, then abandon
        of the device; pt_prot_fail++ at the abandon).
        A STALL IS NOT RETRIED (Gate 2 attempt 1, C6: the text picks one). Reasons: it is the rule R0573 applies to the keyboard's E18 (KB-7.5); it is what usbh_ctl_result_retry does for every STALL of every control request in the
        file (:652), so retrying would be a NEW behaviour for both E18s; and HID 1.11 gives no rule to follow: Appendix G (PDF p.88) marks Set_Protocol "Required" of a boot mouse and 7.2.6 (PDF p.64) says it "is supported by
        devices in the boot subclass", and neither says what a host does after a STALL of it [PRIMARY, silent: re-read]. THE PRICE, STATED: behind the TT a transaction error is reflected as a STALL status (USB 2.0 11.17.1, as
        ADR-0090 A2.1 rule 2 reads it), so a STALL on a LOW-SPEED mouse behind the internal hub's TT is not separable from the device's own answer and both are taken as the device's answer: ONE transient fault on the one
        request can silence the mouse for the whole session (a retry-less single point of failure on the board's one mouse). It is accepted because without the request the report layout is unknown (No Fabricated Knowledge), the
        RP2040 sends the request and ignores the answer (main.c:333) only because TinyUSB has already sent it [EXT, G0 1.5], and HP1 reads it on his mouse. An HP1 REFUTED is a corrective release (which may then add one retry
        on STALL to BOTH E18s, with its own text), not a reading of this one. The S2b mouse is low speed, hub port 1, slot 1, mps 4, bInterval 10 [OBS s2b_usbh_records.txt #16 (dev: speed=ls vid=0x046d pid=0xc05a) and #17
        (if: cls=3/1/2 ep=0x81 mps=4 bint=10); revision 1 cited #50 and #61, which are epst records (n=802): corrected, Gate 2 attempt 1, N1]. The 1 s wait for a disconnect is E15's alone (U7) and is NOT taken for E18. [CONV; REPO]
MJ-6.4  MOUNT. A pipe is a MOUSE PIPE when it is the first interrupt-IN pipe of a HID interface (dci != 0, hid != 0) with cls[0] == 3, cls[1] == 1, cls[2] == 2, the glue is enabled (R0573's kbt magic good, MJ-8.1), and
        SET_PROTOCOL(boot) for it completed with CC_SUCCESS: pk is then 1. At E16, BEFORE the pipes are armed, usbh_enum_e16 calls usbh_ptr_mount(ws, pi) for each pk != 0 pipe. For a mouse pipe: if
        am_hid_mount_add(&mouse_mnt, ws, pi) returns true (the first mouse interface; the mouse's tracker is a SECOND instance beside the keyboard's, so that a mouse's unplug can never emit the keyboard's STATUS detached,
        which makes the Pi release every held key: main.c:57-62 [REPO]): am_mouse_report_init(&mouse); the staged frame DEV_STATUS(0x01) (ARG = AM_PKT_DEV_ATTACHED) is published (MJ-8.4); the tick's first-run flag is
        set (MJ-6.5). A second mouse interface's add returns false: no frame. Order, as the RP2040's (am_hid_mount_add, then init, then DEV_STATUS: main.c:323-337) and as R0573's keyboard (mount before the first arm, so
        the first frame of the stream is the attach). [REPO; CONV]
MJ-6.5  THE TWO TIMED DUTIES (A1.2 (13) and (16), A2.4's row "P5"), carried as ratified, for the MOUSE, as the RP2040 carries them (main.c:440-476, ptr_service :463-476): while at least one mouse interface is mounted (am_hid_mount_count > 0),
        (a) THE FLOOR: at least every 8 ms the current button word is stated, moving or still: am_mouse_report_floor(&mouse, usbh_ptr_cb_mout, ctx), which emits ONE PTR_BTN frame and sets have_previous; no motion is
        ever synthesised [REPO am_mouse_report.c:139, am_mouse_report.h:98-106; A1.2 (16)]; (b) THE REPEAT: DEV_STATUS(0x01) once per second (A1.2 (13): "the firmware repeats DEV_STATUS once per second while a device is attached"). They are
        run by usbh_ptr_tick(now), called by usbh_worker_step on every step, NEVER from a report completion (the RP2040's rule, main.c:455-458: the supplied proposal re-entered the stack from a callback). The worker
        passes the counter's value `now` and, at usbh_ptr_init, the two periods in counter ticks (usbh_ms(8) and usbh_ms(1000), computed by the worker: the glue calls no clock and does no division by the frequency);
        usbh_ptr_tick compares (int64_t)(now - next) >= 0 (a form that survives the counter's wrap as the RP2040's (int32_t) form does), sets next = now + period and, on the first call after a mount (the first-run flag),
        sets both deadlines to now + period without emitting (so the attach frame of the mount is not followed at once by a duplicate). Floor and repeat are independent, each a group of one frame published on its own
        (MJ-8.4). [CONV from main.c; INF]
        Reason, stated because an in-memory wire cannot lose a byte: the duties exist so that "the Pi's gap rule and its button recovery both need samples to arrive when nothing moves" (am_mouse_report.h:98-104;
        A1.2 (12), (13), (16)): the floor is what repairs a button word after a SEQ gap (the bridge's clear_pointing) and the repeat is what restores a lost attach. The wire is loss-free by construction only while core
        0 drains; the ratified behaviours are what the guest sees, and Smallest Correct Change carries them (A2.2 (3): "the same events"). The arguable point, stated for Gate 2 (docs/gate0_research.md 6.2): should an
        in-memory wire carry a keep-alive at all? The cost is 125 frames and 1 a second, 630 bytes a second, against a ring drained at up to 16 bytes a call, 28,300 calls a second (R0573 KB-10.2) [INF from R0573]: not a
        capacity question. A later release may drop the duties with its own text. [CONV]
MJ-6.6  DEVIATIONS FROM THE RP2040 (named, with their reasons; every other behaviour is the RP2040's): (1) the tick's first-run rule above (the RP2040's statics g_ptr_next_floor_ms and g_ptr_next_status_ms, main.c:67-68, start at 0 and are never reset, so a remount's first
        floor and repeat are immediate; the Pi's are one period later; no frame is lost: the attach frame states the attach and the button word is 0 until a report); (2) the room test before each report, floor and repeat and the mouse's pending slot (MJ-8.5, MJ-8.10), which have no UART counterpart (a UART loses bytes in the line; the ring never loses a frame the glue has spent a SEQ number on); (3) SET_PROTOCOL's STALL means "not driven" (the RP2040 ignores the outcome:
        main.c:333 casts the call to void). Reasons: (1) determinism and tidiness; (2) the arm of a "no gap by construction" invariant; (3) the report layout is only known after the request (MJ-6.1).
MJ-6.7  THE REPORT. In usbh_pipe_event, for a completion CC_SUCCESS or CC_SHORT on a pipe with pk == 1, AFTER the existing count, length and civac of the report buffer (usb_enum.c:188-194) and BEFORE the pipe's re-arm:
        usbh_ptr_report(ws, pi, len): (a) the first min(len, 8) bytes are copied into a private array on the stack (8 = the largest low-speed interrupt payload and the largest the unit reads; USB 2.0 5.7.3, text layer
        lines 2946-2949, re-read: "Low-speed devices are limited to eight bytes or less maximum data payload size"; a full-speed or high-speed mouse sends more and the unit reads three: the copy is of the FIRST 8) - the
        controller's buffer is never read by a unit, and the order "copy, then re-arm" is a rule: the re-armed TD reuses the buffer (R0573 KB-6.4 (b), G0 HK-F20); (b) len < 3 (AM_MOUSE_REPORT_MIN_LEN): pt_short++ and
        nothing else (a report below three bytes cannot carry a displacement pair: the unit ignores it entirely, am_mouse_report.h:89-91, am_mouse_report.c:92); (c) am_hid_mount_has(&mouse_mnt, ws, pi) false: counted and dropped; (d) the
        room test of MJ-8.5 (15 bytes); on failure the report is PARKED whole in the pending slot (MJ-8.10), not fed, pt_park++, no SEQ spent, steps (e) and (f) are skipped and the arm decision (g) refuses the pipe, which is a hold whatever free reads at that second look (the slot is occupied: MJ-8.2, MJ-8.10); (e) pt_rep++; am_mouse_report_feed(&mouse, copy, min(len, 8), cb_mout, ctx) with cb_mout the value stored at init;
        the callback builds an am_kbd_out_t{type, arg} and calls am_packetizer_send (main.c:88-95: the RP2040's ptr_emit) - at most three frames, buttons before motion; (f) publish (MJ-8.4); (g) the arm decision
        (MJ-8.2). A report of 4 or 5 bytes (wheel, pan) is fed whole and the unit reads past the wheel (am_mouse_report.h:25-27, am_mouse_report.c:89 [REPO]; HID B.2: "3 to n: device specific (optional)"). [CONV; REPO; PRIMARY]
MJ-6.8  THE UNIT'S MEANING, restated so that the tests can type it (all [REPO am_mouse_report.c], unedited): buttons = report[0] & 0x07 (left bit 0, right bit 1, middle bit 2: the project's mapping, [CONV, R0473] -
        HUT 1.7 gives Button 1 as the primary button and the AHRM puts left on pin 6 and right on pin 9, node0182/node017D); a PTR_BTN frame is emitted on a CHANGE and on the FIRST report after init; dx and dy are
        converted by acc += delta * 200, out = acc / cpi, clamped to +/-127, residual kept, residual capped at +/-4*127*cpi; zero results are not sent; the order of the frames is BTN, then DX, then DY.
        CPI is 1000 [INHERITED: MJ-19, AM_MOUSE_DEFAULT_CPI, owner Francesco, R-USB-PTR-CPI]; 200 counts per inch is the Amiga's [AHRM node0181, node010A]. The identity sign mapping is MJ-1.4 (b).
MJ-6.9  UNMOUNT. usbh_ptr_unmount(ws, pi) is called for each mouse pipe at the point where the removal path has stopped the slot's endpoints and before the slot is freed (R0573 KB-9.1's place: children first, deepest
        first). If am_hid_mount_remove(&mouse_mnt, ws, pi) returns true (the last mouse interface): am_mouse_report_init(&mouse) (the buttons and the residuals are forgotten), then DEV_STATUS(0x00) is staged and
        published (the RP2040's order, main.c:367-370); the guest model clears the mouse's buttons and pending motion on it (am_pointing_post, src/machine/am_pointing_model.c:304-327: "A DETACH ... clears that device's
        state, so an unplugged mouse cannot strand a held button" [REPO]); pk and held are cleared; the pending slot is emptied without being fed (pt_pdrop++ if it held a report: a parked report is never fed after DEV_STATUS(0x00), MJ-8.10); the pipe is not re-armed. The tick stops (the count is 0). A Transfer Event for a gone slot is counted late and
        dropped (R0573 KB-9.2). A mouse pipe DISARMED by the controller-error path (USBH_ACT_DISARM) while the device stays enumerated is unmounted the same way (R0573 KB-9.3). Rule 1 (A2.1: a connection change on a
        live child whose port is no longer enabled is a detach then an attach) takes this same path (unmount, then a fresh enumeration, then mount). J_EPRESET of a mouse pipe re-arms under MJ-8.2. [REPO; CONV]


7. THE JOYSTICK PATH
--------------------

MJ-7.1  THE JOYSTICK THE Pi DRIVES is the Speedlink COMPETITION PRO EXTRA USB, VID:PID 0x0079:0x181C, interface class 3/0/0 (one HID interface, interrupt IN 0x81, wMaxPacketSize 64, bInterval 8, a 9-byte report [OBS
        s2b_usbh_records.txt #58-#59, R0472 diag 2 "29 interrupt-IN transfers of 9 bytes each"]), through the stored descriptor of am_pad_quirk.c walked by core 0 (MJ-10.1) and decoded on core 3 by the unedited am_pad_report.
        A joystick has no boot protocol (HID Appendix B lists the keyboard and mouse only; Boot Interface Subclass 1 with protocols 1 and 2: text layer lines 502-513 [Gate 0 read]), so its report layout is whatever its
        report descriptor says (G0 2.2); that is why the descriptor is needed at all. [PRIMARY HID; REPO]
MJ-7.2  THE D1 a RULE, WRITTEN EXACTLY. ADR-0090 A2.1 RULE 2 (D11.4, spec E15) gains one paragraph, placed after the rule's last sentence ("THE SESSION'S CHOICE (A2-iv): the TT condition ..."; docs/adr/0090-*.md, the
        block A2.1 "RULE 2"), by Amendment A4 (docs/adr_0090_a4_draft.txt A4.1). Its words:
          "NAMED DEVICE (A4, R0574; his D1 a, 'a: mai la richiesta (Recommended)', 2026-11-26). The Speedlink Competition Pro Extra USB, VID:PID 0x0079:0x181C - the identity of am_pad_quirk.h's
           AM_PAD_QUIRK_CPRO_VID and AM_PAD_QUIRK_CPRO_PID, which core 0 publishes to the worker in the cell ptt - is NEVER asked for the report descriptor of any interface, at any enumeration of any boot, the first
           included: at E15 the request is not made for an interface of a device whose VID:PID is the named one; the HID record reads 'rd=named' where a learned skip reads 'rd=skip'; the device is not added to the
           learned list (it needs no entry). The named device's interface is driven from the stored descriptor (ADR-0034 A2.2 (3): 'the Competition Pro's application driver, which claims its VID:PID and walks the
           stored descriptor'). The learned list, the late drop and the one-second wait are UNCHANGED for every other device. The named identity is consulted only when ptt carries its magic (A4.1)."
        In the code: usbh_enum_e15_next's existing test `if (usbh_dropped(vidpid))` (usb_enum.c:909) becomes `if (usbh_dropped(vidpid) || usbh_named(vidpid))` under AM_CORES_USB_PTR, where usbh_named is a static of
        usb_enum.c (worker range: reads the cell through S.cells, the pointer the worker already holds, U10's last clause; no project header is included; no VID:PID literal is spelled in the worker's range), true iff
        ptt.magic == 0x50545431 and vidpid == ptt.vid << 16 | ptt.pid. The branch it takes is the existing one except for the HID record's kind (USBH_HID_NAMED, MJ-12.1) and pd_named++. [CONV for the form; the rule is HIS]
MJ-7.3  WHY, in the words the record supports (No Magic): at S2b the device left the bus at its report-descriptor request and came back as 0738:2217 (4 enumerations that made the request ended in the switch, 4 that did not
        stayed on the bus; one device throughout) [OBS, G0 4.2 (4)]; the replug (rd=skip, the learned list holding 0079:181C) stayed 0079:181C for 355 s [OBS #57-#95; the question check, item 4]; the RP2040 never asks
        for it (C-PAD3, R0472) and "today" is the RP2040 [OBS R0472 sitting 3, R0565 boot 1]. The rule decides the question by construction, by the route the RP2040 took, at the price of ONE NAMED DEVICE in a ratified
        rule. THE CAUSE of the switch is NOT established (association, not cause: G0 4.3 (a)); the rule works around it, it does not explain it, and says so (R-USB-CPRO-CAUSE). THE PRICE HE ACCEPTED (his D1 a text):
        "un clone con lo stesso codice ma un altro descrittore sarebbe letto male". [OBS; INF; his D1 a]
MJ-7.4  CLASSIFICATION. At E16, BEFORE the pipes are armed, for each HID pipe (dci != 0, hid != 0) with cls == {3,0,0} of a device whose VID:PID satisfies usbh_named (MJ-7.2): pk = 2, the pad pipe, if ptt.state == 1
        (pd_map = 1) and the glue is enabled; with ptt.state == 2 (pd_map = 2) pk = 2 too and the pad is REFUSED (MJ-7.11). Every other class 3/0/0 interface is NOT a pad pipe: pk stays 0, pd_other++, the pipe is armed,
        counted and dropped exactly as P3 ships it (R0573 KB-6.10), and NO frame is sent for it (MJ-7.12). A device of the named VID:PID whose interface is not 3/0/0 is not a pad pipe either. [CONV]
        [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01: under AMINDS_USB_PAD a pad pipe is (a) the named device's interface, unchanged, or (b) a class 3/0/0 interface whose descriptor the selection DROVE (pm != 0); every other 3/0/0 interface stays as written (pk 0, pd_other++, armed, counted, dropped, no frame). (R0576 SPEC OP-13.1; OP-7.1) The text above is left as it was written.]
MJ-7.5  NO CLASS REQUESTS to a pad pipe: no SET_IDLE, no SET_PROTOCOL (HID 7.2.6, PDF p.64: "This request is supported by devices in the boot subclass"; a 3/0/0 interface is subclass 0, not a boot interface; the RP2040
        sends none to the pad either: main.c:338-356 sets no protocol "that being supported only for a boot interface", and cpro_* sends none). The enumeration of the named device is therefore SET_CONFIGURATION and nothing
        else before the arm. [PRIMARY; REPO]
MJ-7.6  MOUNT (a supported pad). At E16, before the arm: usbh_ptr_mount(ws, pi) for a pk == 2 pipe: the map is copied from ptt into usbh_state ONCE at usbh_ptr_init (a byte loop, MJ-4.6); if
        am_hid_mount_add(&pad_mnt, ws, pi) returns true (the first pad interface; the pad's tracker is a THIRD instance, main.c:56-64): pad_sw_last = 0; DEV_STATUS(AM_PKT_DEV_SWITCH | AM_PKT_DEV_ATTACHED = 0x03) is
        staged and published (MJ-8.4); pd_mount++. NO SW_STATE frame is sent at mount (the RP2040's g_pad_sw starts 0 and a frame is sent only when the word differs from it: main.c:404-408). A second pad interface's add
        returns false: no frame, and it is not decoded separately (one pad map, one state: R-USB-PTR-MULTI, as the RP2040's single g_pad_map). [REPO; CONV]
        [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01: under AMINDS_USB_PAD the map copied from ptt is a TEMPLATE for the named device's slot; every pad has its own slot and is decoded separately; a later pad's add still sends no frame (one switch device for the guest, the OR of the words). (R0576 SPEC OP-13.2; OP-6.4, OP-7.2) The text above is left as it was written.]
MJ-7.7  THE REPORT. In usbh_pipe_event, for a completion CC_SUCCESS or CC_SHORT on a pipe with pk == 2, after the count, length and civac and before the re-arm: usbh_ptr_report(ws, pi, len): (a) len == 0: counted by
        the existing xfer and otherwise ignored (a zero-length data packet carries no state; the unit would read all fields absent and report "all open", USB 2.0 5.7.3 does not forbid a zero-length packet); (b) the first
        min(len, 64) bytes are copied to a private array on the stack (64 = the largest full-speed interrupt payload, USB 2.0 5.7.3 text layer line 2946, re-read; the stored map's fields end at bit 71 = byte 8: the copy
        bound never hides a field); (c) am_hid_mount_has(&pad_mnt, ws, pi) false: counted, dropped; (d) the room test of MJ-8.5 (5 bytes): failure discards the report un-fed, pd_lost++, no SEQ spent (the pad needs no slot: the named device restates its state 8 ms later, MJ-8.5); (e) pd_rep++;
        sw = am_pad_report_to_sw(&pmap, copy, copied length); (f) if sw != pad_sw_last: pad_sw_last = sw, ONE SW_STATE frame (AM_PKT_SW_STATE, sw) is staged and published (MJ-8.4), pd_chg incremented from the publisher's result (MJ-8.4); an unchanged word
        sends NOTHING (the stream is continuous at 122 reports a second whether or not the stick moves: S2b #42, #65-#95 [OBS]; sending per report would flood the wire, and the RP2040 sends on change: G0 4.2 (1)); (g) the
        arm decision (MJ-8.2). [REPO main.c:400-409; CONV]
        [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01: under AMINDS_USB_PAD (b) the 64-byte argument holds for the named pad only: a generic pad's selected report is at most B = min(MPS, 64) bytes and every report of its descriptor at most the MPS, else MULTIPKT; (d) a report that finds no room is not discarded: its word is stored and the publication deferred by the dirty flag (pd_lost stays, expected 0); (e) the glue checks the Report ID byte first (px_rid on a mismatch), and for the named device, report_id 0, nothing changes. (R0576 SPEC OP-13.2; OP-5.2, OP-7.3, OP-7.5) The text above is left as it was written.]
MJ-7.8  THE DECODE, with the vectors the test types (hand-derived from the stored descriptor, re-checked at this Gate 1 by a scratch script that reads am_pad_quirk.c and is not part of the repository; the vectors are
        typed in the test, NOT computed from the unit [INF, arithmetic]). The 123 bytes declare, in this order [INF from HID 6.2.2.x; G0 3.3 agrees]: 15 one-bit buttons (usages 1-15) at bit offsets 0-14; 1 constant bit at
        15; a 4-bit Hat Switch (logical 0..7, null state) at 16; 4 constant bits at 20; four 8-bit axes X, Y, Z, Rz (logical 0..255) at 24, 32, 40, 48; two 8-bit Simulation Controls bytes (Accelerator 0xC4, Brake 0xC5) at 56
        and 64; 72 input bits = a 9-byte report; four LED-page OUTPUT items (never written by Aminds, MJ-7.5); no Report ID. The map core 0 builds (T-WALK): ok, report_id 0, hat {16, 4}, hat_logical_min 0, max 7,
        button[0] {0, 1}, button[1] {1, 1}, axis_x {24, 8} range 0..255, axis_y {32, 8} range 0..255. The rules of the unit [REPO am_pad_report.c, unedited]: hat value v in the logical range -> hat_to_switches(v - min):
        0 forward, 1 forward+right, 2 right, 3 back+right, 4 back, 5 back+left, 6 left, 7 forward+left; a value outside the range closes nothing; an axis closes its LOW switch when v <= lmin + (lmax - lmin)/4 and its HIGH
        switch when v >= lmax - (lmax - lmin)/4, here 63 and 192 (255/4 = 63): X low = left, X high = right, Y low = forward, Y high = back; fire 1 and fire 2 are the first two buttons in descriptor order (bits 0 and 1).
        SW bits: forward 0x01, back 0x02, left 0x04, right 0x08, fire1 0x10, fire2 0x20. Vectors (report bytes 0..8 in hex -> the SW word; where a vector ends in "..." the remaining bytes are those of the neutral vector):
          00 00 0F 80 80 80 80 00 00 -> 0x00 (neutral: hat null 0xF, axes 128)         00 00 0F 00 80 80 80 00 00 -> 0x04 (X = 0: left)
          00 00 0F 3F 80 80 80 00 00 -> 0x04 (X = 63: low edge)                          00 00 0F 40 80 80 80 00 00 -> 0x00 (X = 64: inside)
          00 00 0F FF 80 80 80 00 00 -> 0x08 (right)   00 00 0F C0 80 ... -> 0x08 (X = 192)   00 00 0F BF 80 ... -> 0x00 (X = 191)
          00 00 0F 80 00 80 80 00 00 -> 0x01 (Y = 0: forward)   00 00 0F 80 FF 80 80 00 00 -> 0x02 (Y = 255: back)   00 00 0F 00 00 80 80 00 00 -> 0x05 (left+forward)
          01 00 0F 80 80 80 80 00 00 -> 0x10 (button 1)   02 00 ... -> 0x20 (button 2)   03 00 ... -> 0x30   04 00 ... and 00 01 ... (buttons 3 and 9) -> 0x00 (not mapped)
          hat v at byte 2 (00 00 0v ...), axes neutral: v = 0 -> 0x01, 1 -> 0x09, 2 -> 0x08, 3 -> 0x0A, 4 -> 0x02, 5 -> 0x06, 6 -> 0x04, 7 -> 0x05, 8 -> 0x00
          short reports (the unit's absent-field rule: a field not carried is ABSENT, never zero): len 3 (00 00 0F) -> 0x00; len 1 (01) -> 0x10; len 0 is never decoded (MJ-7.7 (a)).
        The C-PAD1/C-PAD2/C-PAD3 mapping and thresholds are the project's [INHERITED, MJ-19]; the hat's origin has no primary source (HID 1.11 and HUT 1.7 are silent: G0 2.2) and the Competition Pro's hat never moves
        (R0472 sitting 1 [OBS]), so the hat vectors test the unit's convention, not a source.
MJ-7.9  DEVIATIONS FROM THE RP2040 (named): (1) the pad's report is decoded from a copy on the stack, not from the controller's buffer; (2) the room test before each report (MJ-8.5); (3) a zero-length packet is ignored
        (MJ-7.7 (a)); (4) the pad is armed only for the NAMED device (MJ-7.4, MJ-7.12: the RP2040 drives any pad whose descriptor the walk accepts; his question E1); (5) the cell instead of the in-firmware walk at mount (the
        walk is the same function on the same 123 bytes, core 0 running it once: MJ-10.1). The frames, the order and the "only on change" rule are the RP2040's.
        [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01: (4) under AMINDS_USB_PAD the deviation CHANGES SIDE: the Pi drives every classified pad, and the pad is not armed for an interface the selection refused; the named differences from the RP2040 are the COMPLETE list of R0576 OP-1.5. (R0576 SPEC OP-13.1; OP-1.5) The text above is left as it was written.]
MJ-7.10 UNMOUNT. usbh_ptr_unmount for a pk == 2 pipe, at the removal point of MJ-6.9: if am_hid_mount_remove(&pad_mnt, ws, pi) returns true: pad_sw_last = 0 and DEV_STATUS(AM_PKT_DEV_SWITCH = 0x02) is staged and
        published; pd_unmount++; the guest model clears the switch device's state on it (am_pointing_post: "if (!m->sw_present) m->sw = 0u", src/machine/am_pointing_model.c:323-326 [REPO]). NO SW_STATE(0) frame is sent: the
        RP2040 sets g_pad_sw = 0 and sends only the DEV_STATUS (main.c:371-374; cpro_close :246-257), so a closed direction or button at the unplug is released by the detach alone. (Gate 0's P14 said "SW 0 frame then
        DEV_STATUS 0x02": WRONG, corrected here against the code and the model.) A disarm and rule 1 take the same path (MJ-6.9). [REPO]
        [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01: under AMINDS_USB_PAD unchanged for the LAST pad; for a pad that leaves while another remains its word is cleared, its slot freed and the combined word recomputed and published (a held fire of the pad that went is released). (R0576 SPEC OP-13.2; OP-7.6) The text above is left as it was written.]
MJ-7.11 THE REFUSED PAD (ptt.state == 2: core 0's walk of the stored descriptor returned false: a defect of the build, the descriptor being the project's own). usbh_ptr_mount for the pk == 2 pipe stages and publishes
        DEV_STATUS(AM_PKT_DEV_SWITCH | AM_PKT_DEV_UNSUPPORTED = 0x06) ONCE (the RP2040's pad_dev_unsupported, main.c:122-126; AM_PKT_DEV_UNSUPPORTED 0x04 is the contract's reserved bit 2, which the Pi IGNORES on receipt:
        R-PAD1), pd_unsup++, and the pipe is NOT ARMED (usbh_ptr_arm_ok returns "do not arm" for it and sets no held flag): the RP2040 "requests no reports" for a refused pad (main.c:352-355: "nothing here can be parsed");
        arming it to count and drop would be polling for nothing. The pad tracker is not added to, so no unmount frame follows. Note: arg 0x06 has bit 0 clear, so the model reads it as "switch device detached" and clears
        its switch state (am_pointing_post, bit 0 = 0 -> sw_present = false, sw = 0): harmless at mount. A sibling pk == 0 interface is NEVER sent this frame (MJ-7.12). [REPO; CONV]
        [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01: under AMINDS_USB_PAD the refusal frame 0x06 is sent only while the pad tracker is empty; with a generic pad mounted it is not sent ("harmless at mount" assumed a single pad) and is counted in px_mfull. (R0576 SPEC OP-13.2; OP-7.10) The text above is left as it was written.]
MJ-7.12 OTHER JOYSTICKS (his D1 a: "gli altri joystick come oggi, piu' i byte del descrittore scritti nel log"; under his question E1's Recommended answer a): a class 3/0/0 interface of any other device is NOT driven: no
        pad pipe, no map, no frame to the guest (not even DEV_STATUS 0x06, which would clear the real pad's switch state through the model: MJ-7.11), the interface armed, counted and dropped as P3 ships it, pd_other++;
        its report descriptor is requested as P3 requests it (E15, rule 2 and the late drop unchanged), and its BYTES are written to the log (MJ-9). "As today" means, on the Pi, what P3 does today: count and drop. The
        RP2040 would walk and drive such a pad; that difference is DECLARED (MJ-7.9 (4)) and WAS his question E1, ANSWERED a (docs/gate1/risposte.md: "a: solo Competition Pro (Recommended)"): his explicit ok narrows his Q6 a for R0574 only, at the price he accepted - joysticks read from their descriptor are owed by a later Native USB release before the milestone closes, which uses the descriptors this release logs (R-USB-OTHERPAD, MJ-17). Reason for a: the receiver 3151:4011's interfaces if1
        (rdlen 177, mps 16) and if2 (rdlen 20, mps 8) are class 3/0/0 non-boot interfaces that delivered nothing at S2b [OBS s2b_record.md; G0 0.2]; the walk accepts any descriptor with a hat or an X/Y pair and two
        buttons, whatever the collection's usage (am_hid_descriptor.h:119-122 [REPO]), so a mouse-like or consumer-control interface could be accepted as a pad and, with ONE pad state, could take the place of the real
        joystick; its descriptor is on no record (G0 4.3 (b) is the same gap for 0738:2217). [INF; CONV]
        [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01: under AMINDS_USB_PAD SUPERSEDED for the interfaces that pass the selection's two layers (they are driven); it STILL HOLDS, word for word, for every interface that does not (not driven, no frame, not even 0x06, armed, counted, dropped, descriptor bytes in the log). His E1 a price is paid by R0576. (R0576 SPEC OP-13.1; OP-4, OP-6) The text above is left as it was written.]
MJ-7.13 THE SECOND IDENTITY, 0738:2217, is NOT driven (it is not the named VID:PID): if it ever appears (the device switches by its own cause after the named skip: FP21), its class 3/0/0 interface falls under MJ-7.12, its
        descriptor is requested and printed (MJ-9), the joystick is silent, and a replug returns the device to 0079:181C (S2b #54-#59 [OBS]). This is the case the dump exists for. HP9 reads it.

MJ-7.14 WHAT THE WIRE CARRIES FOR THE PAD (the question Gate 0 left to Gate 1): NO FLOOR AND NO REPEAT. The pad's frames are DEV_STATUS at mount (0x03), DEV_STATUS at unmount (0x02), the one refusal frame (0x06) and
        SW_STATE on change: the RP2040's (main.c:338-356, 371-374, 400-409, and the C-PAD3 driver :215, :246-257); its ptr_service counts the MOUSE tracker alone (main.c:463-466) and the Competition Pro's Gate 4 reading
        ("today": R0472 sitting 3, R0565 boot 1) was made with exactly that. A DISCREPANCY IS NAMED, not hidden: the ratified words of A1.2 (13) and (16) are "while a device is attached" ((13): "The firmware repeats `DEV_STATUS`
        once per second while a device is attached", docs/adr/0034-*.md:839-840; (16): "The firmware sends a sample at least every 8 ms while a device is attached", :860-861; re-read at this Gate 1), which would cover a switch device, while A2.2 (3)'s restatement and the code say "pointing". P5 follows the code and A2.2 (3): the
        reasons are (a) "the same events, in the same order" is the milestone's objective and the pad's "today" is the RP2040's; (b) the repeat's purpose is a lost ATTACH, which "gates nothing" (A1.2 (13)), and the
        floor's purpose is the button word after a gap, which on this wire opens only through a dropped edge group (a FAIL, IP4) and never through a lost line byte; (c) a pad floor would add 125 SW_STATE frames a second
        (625 bytes a second) for no event the RP2040 sends. The alternative (carry both for the pad, the ratified words read literally) costs those frames and changes the pad's "today"; it is an ARGUABLE POINT for Gate 2
        and for his ratification of A1 (MJ-20.3 (v)), not a question. Consequence stated: a pad direction or fire that the guest's model lost to a SEQ gap is restored by the next change of the report, not by a timer
        (R-USB-PTR-DROP). [CONV; REPO; INF]

8. THE WIRE'S THREE TENANTS
---------------------------

MJ-8.1  ENABLED. usbh_ptr_init, called once by core 3 right after usbh_kbd_init and before the first poll, takes `enabled` from R0573's glue: if usbh_kbd_init disabled the keyboard glue (kbt's magic wrong, R0573 KB-4.5) the
        pointing glue is disabled too (one wire, one set of tables' health, no tenant without the others); it also reads ptt (MJ-4.3, MJ-4.5), copies the map, stores usbh_ptr_cb_mout in usbh_state (K3), the two
        periods (MJ-6.5), initialises the mouse unit (am_mouse_report_init), the mount trackers (am_hid_mount_init x2), pad_sw_last = 0, and sets pd_map. It reuses R0573's packetizer, stage and cell pointers (MJ-4.8). [CONV]
MJ-8.2  THE ARM DECISION, per kind (R0573 KB-6.9 generalised; the three arm sites are the same three: E16's loop, the re-arm after a report and after CC_MISSED, the arm after J_EPRESET). A pipe with pk != 0 is armed
        through usbh_ptr_arm_ok(ws, pi) (a pk == 0 and kbd == 0 pipe as P3 ships it; a kbd == 1 pipe through usbh_kbd_arm_ok): free = 512 - (wr - ldar rd); the pipe is armed when free >= need(kind): mouse 15, pad 5,
        keyboard 100 (R0573). need(kind) is the largest group one report of the kind can stage: a mouse report stages at most THREE frames (BTN, DX, DY: am_mouse_report_feed's three call sites, MJ-5.4) = 15 bytes; a
        pad report stages at most ONE frame = 5 bytes (MJ-7.7 (f)); a keyboard report at most 20 frames = 100 bytes (R0573 KB-6.7). Otherwise the pipe record's held flag (R0573's, shared) is set, the kind's hold counter
        is incremented ONCE per hold episode (pt_hold or pd_hold) and the pipe is NOT armed; usbh_ptr_hold_poll, called by usbh_worker_step beside usbh_kbd_hold_poll on every step, FIRST feeds the mouse's parked report if one waits and 15 bytes now fit (MJ-8.10), THEN arms each held pk != 0 pipe whose
        need now fits; a mouse pipe is never armed while the pending slot is occupied (usbh_ptr_arm_ok refuses it and hold_poll skips it). EVERY REFUSAL OF THE ARM TEST IS A HOLD (Gate 2 attempt 2, C-A): usbh_ptr_arm_ok refuses a mouse pipe either because free < 15 or because pend_len != 0, and in EITHER case it sets the pipe record's held flag (and counts pt_hold once per episode, when the flag was clear) exactly as the free-space refusal does; the refusal for the occupied slot is not a lesser one. WHY IT MUST: the room test of MJ-8.5 and the arm decision (g) are two separate calls with two reads of free (ldar rd each), and between them core 0 can drain: free 14 at the room test (the report is PARKED), free 30 at the arm test (the free-space part now says "arm"); only the pend_len != 0 refusal stops it, and a pipe refused without being marked held would never be armed again, because hold_poll arms only held pipes: the mouse would be neither armed nor held, dead and silent, with pt_hold, pt_lost and every identity reading healthy. The same sentence holds at the three arm sites (E16's loop, the re-arm after a report and after CC_MISSED, the arm after J_EPRESET): each calls usbh_ptr_arm_ok and each refusal is a hold; usbh_ptr_hold_poll's loop over the held pipes is the only way back. A held pipe has no TD outstanding: the device NAKs and keeps its report (R0573 KB-6.9; xHCI: no TD queued, no transaction [G0 HK1-adjacent, read on the board only if it ever happens]). Removal,
        disarm and J_EPRESET clear held. The three needs are CONVENTIONS with this derivation, not measurements. [CONV; INF]
MJ-8.3  ONE FREE-SPACE FUNCTION, ONE PUBLISHER, AND THE WHOLE OF THE PUBLISHER'S CHANGE (amends R0573 KB-6.6 and KB-6.5's neighbourhood; Gate 2 attempt 1, C2). R0573's publisher, as KB-6.6 writes it, does four things that are
        the KEYBOARD's and not the ring's: it adds the group's frames to kb_fr, adds the dropped frames to kb_drop, resets the keyboard's unit (am_hid_report_init(&rep)) on a drop, and the stage guard of KB-6.5 resets the stage
        together with that same unit. With a mouse and a pad staging through the same stage those cannot stay: kb_fr and kb_drop would count the mouse's frames as the keyboard's (breaking IP1's disjoint sum), and a mouse or pad
        edge group dropped by the shared publisher would make the next keyboard report MAKE every held key (NEW-3 of the Gate 1 record). THE CHANGE, UNDER AM_CORES_USB_PTR in usb_kbd.c, the #else text being R0573's unchanged
        (so that every image without the option, the R0573 keyboard image included, is cmp-identical, MJ-3.6), IS EXACTLY:
        (1) usbh_kbd_publish becomes EXTERN (still noinline, still that name: KB-12.5 finds it by name) with the signature `usbh_pub_t usbh_kbd_publish(void)`, usbh_pub_t = { uint32_t published; uint32_t dropped; } (two words,
            returned in x0 under AAPCS64: no memory and no helper; Gate 3 reads it, MJ-18.3 (k)). It does what KB-6.6 says up to and including the store: free = 512 - (wr - ldar rd); if stage_n <= free the bytes are stored, wr is
            advanced by ONE stlr, kb_wr = the wr stored (kb_wr STAYS in the publisher: it is the ring's copy, shared by every tenant, MJ-12.2) and it returns {stage_fr, 0}; otherwise it returns {0, stage_fr}; an empty stage
            returns {0, 0}; in every case stage_n = stage_fr = 0 afterwards. It no longer touches kb_fr, kb_drop or rep.
        (2) THE KEYBOARD'S four entry points (usbh_kbd_mount, usbh_kbd_unmount, usbh_kbd_report, usbh_kbd_dead) call it and do, from the return and AFTER it, exactly what KB-6.6 did inside it: kb_fr += p.published; and, when
            p.dropped != 0, kb_drop += p.dropped and am_hid_report_init(&rep). The same operations, the same order relative to the stlr (after it), the same counters: the keyboard's behaviour is R0573's.
            THE TENANTS' entry points do likewise with their own counters (MJ-8.4).
        (3) TWO NEW EXTERN HELPERS in usb_kbd.c, both for usb_ptr.o: usbh_kbd_free(void) -> uint32_t, the free bytes (one ldar of rd; no stlr); and usbh_kbd_stage_guard(void) -> uint32_t, which, when stage_over is set, resets the
            stage WITHOUT the keyboard's unit (stage_n = stage_fr = stage_over = 0) and returns the stage_n the overrun reached (non-zero), else returns 0. R0573's own guard (KB-6.5) is NOT edited: it keeps its inline reset
            including am_hid_report_init(&rep) (a keyboard overrun resets the keyboard's unit, as KB-6.5 says); the new helper exists so that a P5 overrun can never reset the keyboard's unit (NEW-3 through another door).
        (4) LINKAGE AND RANGE: usbh_kbd_publish, usbh_kbd_free and usbh_kbd_stage_guard are extern, defined in usb_kbd.o, in the K range, NOT entry points: the worker calls the sixteen entry points only. A3.1's sentence
            "defines extern functions all named usbh_kbd_*; EIGHT of them are the entry points" already admits non-entry extern functions; MJ-5.2 lists the three. The declarations: MJ-2 (usb_kbd.c's row).
        (5) THE ELF CHECK (KB-12.5) is unchanged for usbh_kbd_publish (exactly one stlr, at least one ldar, no exclusive or LSE; found by name, and the symbol is now global, which the check must find); it gains one row,
            usbh_kbd_free: no stlr, at least one ldar, no exclusive or LSE; the literal counts are read again at Gate 3 (MJ-11.5).
        (6) THE KEYBOARD IS PROVED UNCHANGED BY TEST, not by assertion: R0573's T-KBD and T-CELLS are RE-RUN on the candidate (the PTR-ON build, the macro defined) with their keyboard-only expectations unchanged (every
            keyboard counter, frame, drop and resync case), and T-CELLS-P adds the three tenants' interleavings (MJ-13.1). A failure of either re-run is a defect of this change.
        (7) THE R0573 CLAUSES THIS CHANGES are listed once, in MJ-18.2 (a). [CONV; the defect it avoids: a spurious MAKE for every held key after a mouse or pad drop]
MJ-8.4  PUBLICATION. Each entry point of a tenant that can stage frames (usbh_ptr_mount, usbh_ptr_unmount, usbh_ptr_report, usbh_ptr_tick, usbh_ptr_hold_poll [it feeds a parked report, MJ-8.10], usbh_ptr_dead) publishes
        what it staged as ONE unit at its end, through usbh_kbd_publish (MJ-8.3), by R0573 KB-6.6's rule: if stage_n <= free the bytes are stored and wr is advanced by one stlr; otherwise the WHOLE group is DROPPED.
        WHEN THE COUNTERS ARE INCREMENTED (Gate 2 attempt 1, N5), said once for the whole text: every counter that names frames (pt_fr, pt_floor, pt_stat, pt_mount, pt_unmount, pd_chg, pd_mount, pd_unmount, pd_unsup) is
        incremented AFTER the publisher's result, from the counts it returns (the published count to those counters, the dropped count to pt_drop or pd_drop), never at the point of staging; wherever MJ-6 and MJ-7 write
        "pd_chg++", "pd_unsup++", "pt_mount++" at a point of staging, the increment is read at the publisher's return (a dropped group adds nothing to them), so that the counters count PUBLISHED frames only (IP1, IP9).
        The stage (128 bytes) is shared and is EMPTY at the entry of every entry point (each publishes before returning); core 3 is single-threaded, so no two tenants interleave in the stage. tick publishes the floor group
        and the repeat group SEPARATELY (two publications at most per call); AFTER usbh_dead has been called by the guard the tick RETURNS at once and does not stage or publish its second group (Gate 2 attempt 1, N11; T-PTR's
        case and a mutant, MJ-13.2). THE STAGE GUARD of R0573 KB-6.5 applies to every extern entry point of usb_ptr.o that runs units (mount, unmount, report, tick, hold_poll): at the end of the call, BEFORE publication,
        usbh_kbd_stage_guard() (MJ-8.3 (3)) is called; if it returns non-zero the stage has been reset by it (and the keyboard's unit NOT reset) and one note (what=ptstage, n = the value returned) and usbh_dead(USBH_WHY_PTR)
        follow; usbh_ptr_dead only discards an overrun group and never calls usbh_dead (K1). The guard cannot arise for any report: the largest group a P5 entry point stages is 15 bytes against 128 (MJ-8.2). [CONV]
        WHERE THE TWO WORKER CALLS SIT (Gate 2 attempt 2, N-1). usbh_worker_step (usb_worker.c:183-231 at this base) returns early on DEAD and tests S.phase again after each phase. P5 places usbh_ptr_hold_poll and usbh_ptr_tick after the guard's `if (S.phase != USB_ST_DEAD && S.guard != 0u) usbh_dead(USBH_WHY_GUARD)` (usb_worker.c:222) and after R0573's call of usbh_kbd_hold_poll, before the once-a-second block (:225): (1) `if (S.phase != USB_ST_DEAD) usbh_ptr_hold_poll();` then (2) `if (S.phase != USB_ST_DEAD) usbh_ptr_tick(now);`. The second test is not redundant: hold_poll's stage guard can call usbh_dead (above), and when it has, usbh_ptr_dead has already unmounted every P5 interface, so a tick that ran would find the count 0 and stage nothing, harmless; the text does not rely on that: the tick is not called on a DEAD phase. The tick's own guard call of usbh_dead is followed by its immediate return (above). The line numbers are those of this base; Gate 3 reads the places again after R0573's code (MJ-18.3 (f)). [CONV]
MJ-8.5  THE ROOM TESTS THAT SPEND NO SEQ NUMBER (the invariant that makes a P5 report or tick lose no SEQ value): the packetizer spends a SEQ value the moment a unit calls out (am_packetizer_send), and a dropped
        group would leave a GAP, which the bridge answers with a release-all and a clear of both devices' button and switch state (A1.2 (12); am_input_bridge.c:90-100). So BEFORE a unit is called: (a) a mouse report: free >=
        15, else the report is PARKED, not fed (MJ-8.10; pt_park++); (b) a pad report: free >= 5, else discarded un-fed (pd_lost++); (c) the floor: free >= 5, else DEFERRED (pt_defer++; the deadline is not advanced, so the
        next step tries again); (d) the repeat: free >= 5, else deferred (pt_defer++). free is read once (ldar rd) at the top of the test; between that read and the publication core 0 can only advance rd, so a group tested
        to fit always fits (the producer is single-threaded).
        CONSEQUENCES, STATED, and the first draft's sentence WITHDRAWN (Gate 2 attempt 1, C1): revision 1 said that a discarded mouse report "loses its displacement ... and its button word is restated by the floor within 8 ms".
        THAT WAS FALSE. The floor states r->buttons, the unit's PREVIOUS button word (am_mouse_report_floor, am_mouse_report.c:132-139 [REPO]); a report discarded un-fed never reaches the unit, so the unit's word is stale and the
        floor would restate the OLD word every 8 ms; a boot mouse with idle infinity (MJ-6.2, HID 7.2.4) sends a report only on a change, so a discarded RELEASE would leave the guest's button held, re-asserted by the
        floor, until the device's next report, and a discarded press would be a lost click: a STUCK BUTTON. A mouse report that does not fit is therefore NOT discarded: it is PARKED whole in one slot and fed, in order, as
        soon as 15 bytes are free, the pipe being unarmed meanwhile so that the device's next report cannot overtake it: neither its button word nor its displacement is lost, only delayed (MJ-8.10). A pad report discarded
        for room is restated by the NEXT report, 8 ms later: this is true for the NAMED DEVICE ONLY (122 reports a second whether or not it moves: S2b #42, #65-#95 [OBS]) and the named device is the only pad driven
        (MJ-7.12), the pad pipe being unarmed meanwhile and the device keeping its newest state, so the pad needs no slot [INF]; a deferred floor or repeat is a delay. None of these opens a SEQ gap. pt_park, pt_unpark,
        pd_lost and pt_defer are expected 0 (the ring holds 512 bytes against 630 bytes a second of P5 traffic at rest and at most 2,130 while the mouse moves: 100 reports a second of at most 15 bytes, bInterval 10) and
        are INFORMATION in the reader (MJ-16.3), with the slot's identities IP10 and IP10b (MJ-12.4); pt_lost (a mouse report found the slot occupied: it cannot happen with one mouse interface) is a FAIL. The ONLY frames
        that can be dropped after their SEQ is spent are the EDGE groups of mount, unmount and DEAD (one 5-byte frame each: published when free >= 5, which the arm test keeps true while a pipe is ARMED; a pipe that is HELD, a parked mouse above all, has free < 15 and possibly < 5, and an unmount in that window can drop the DEV_STATUS(0x00) group, as R0573 KB-6.6 says of a held keyboard pipe: counted as pt_drop, a FAIL, and the bridge's gap rule clears the guest's state on the next packet; Gate 2 attempt 2, N-3); a dropped edge
        group is a FAIL (IP4, MJ-12.4). [CONV; INF]
        [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01: (b) under AMINDS_USB_PAD a pad report that finds no room is not discarded: its word is stored, nothing is staged, no SEQ value is spent, the dirty flag is set (px_defer) and usbh_ptr_hold_poll sends the combined word when 5 bytes are free (px_flush); "restated 8 ms later" is true of the named device only; pd_lost stays and is expected 0. (R0576 SPEC OP-13.2; OP-7.5) The text above is left as it was written.]
MJ-8.6  THE JOINT-ROOM STATEMENT, so that nobody reads more into the arm test than it says: the arm test guarantees room for ONE report of the kind of the pipe being armed; with a keyboard, a mouse and a pad all armed
        the ring's room is shared and the guarantee is not joint (R0573 KB-6.8 says the same for two keyboards). What makes the whole safe is MJ-8.5: no P5 report or timed frame is ever fed to a unit without room, so a full
        ring costs the mouse a delay (a parked report, MJ-8.10) and delays a floor, never a SEQ value; and the keyboard's R0573 drop rule is unchanged (its group can still drop with kb_drop > 0 when the other tenants have eaten the room
        between its arm test and its report: a FAIL in the reader, with I4). The ring is 512 bytes, four worst keyboard reports; core 0 drains 16 bytes a call, 28,300 calls a second (R0573 KB-10.2): a full ring means core 0
        has not drained for about 0.8 s at rest (512 bytes at 630 bytes a second) or about 0.24 s while the mouse moves (at 2,130 bytes a second) [INF from the figures of MJ-8.5; revision 1 said "tens of milliseconds": the ring takes longer to fill than that, so the conclusion is stronger, Gate 2 attempt 1, N6], which rule L would already have reported. [INF; CONV]
MJ-8.7  DEVIATION FROM THE UART PATH (named): the floor and the repeat of MJ-6.5 are core 3's clock, not the RP2040's; on the UART the three families shared a 115,200-baud line at "roughly 21.7 % duty"
        (am_mouse_report.c:98-100 [REPO]) and a frame could be lost in the line; on the wire none can, except by MJ-8.5's counted paths. The events and their order are the same by construction (one packetizer, one SEQ
        stream) and T-WIRE shows it on recorded streams (MJ-13.1).
MJ-8.8  DEAD. usbh_dead (usb_worker.c:84-94): after S.phase = USB_ST_DEAD and S.dead_why are set and usbh_xhci_dead_rs() has run, usbh_dead calls usbh_kbd_dead(), THEN usbh_ptr_dead(), BOTH BEFORE its own usbh_publish()
        (so that the one DEAD snapshot contains every unmount frame's counts: R0573 KB-9.5 / review_3 M2: a call after the publish would leave kb_wr one frame behind wr for ever and I1c would FAIL every DEAD log). usbh_ptr_dead
        unmounts every mounted mouse and pad pipe through a static helper that carries no guard (best effort: a group is published if the ring has room, MJ-8.4), so that a held button or direction does not stay
        down while "the machine keeps running and only input is lost" (Roadmap, "Core 3"). A core 3 that hangs WITHOUT reaching DEAD writes nothing: a held button stays down (R-USB-KBD-STALL, R0573's row, which now
        names the mouse and pad as well). Gate 3 reads the order on the source and in T-PTR's DEAD case. [CONV; REPO usb_worker.c:84-93] A parked mouse report is discarded BEFORE the unmount frames are staged (pt_pdrop++), so no report is fed after DEV_STATUS(0x00) (MJ-8.10 (5)).
        [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01: under AMINDS_USB_PAD DEAD unmounts every pad best effort and stages ONLY the final DEV_STATUS 0x02: no recomputed SW_STATE for each non-last pad. (R0576 SPEC OP-13.2; OP-7.6) The text above is left as it was written.]
MJ-8.9  The determinism argument is R0573 ADR-0093 D18's and is extended, not re-made: the P5 tenants add WORK to core 0's drain of at most 630 bytes a second (126 frames a second of mouse traffic while a mouse is
        mounted) through the same bounded loop (16 bytes a call); the per-line machine code of core 0 is unchanged by P5 (the drain is R0573's); the TIME of a drain call is a coherence miss on one cache line (D18 (d)),
        which touches rule L, a criterion (MJ-11.3), not the determinism of the published state. [ADR-0093 D18; Manifest 4.4]
MJ-8.10 THE PENDING SLOT (Gate 2 attempt 1, C1; the reviewer's recommended choice (a), recorded here as the choice and named in ADR-0093 A1 for his ratification).
        (1) WHAT: one slot in usbh_state: pend[8] (uint8) and pend_len (uint8; 0 = empty, otherwise 3..8). It holds, whole, the first min(len, 8) bytes of ONE mouse report that passed MJ-6.7 (a)-(c) (len >= 3, the interface
            mounted) and failed the room test (free < 15). It holds REPORTS, not a button state: the report carries the button word and the displacement together and the unit's own edge detection (a PTR_BTN frame on a
            change against the unit's previous word, am_mouse_report.c:105-110) states the latest button word when the report is fed.
        (2) PARK (MJ-6.7 (d)): if pend_len == 0: copy the bytes into pend, set pend_len, pt_park++; the call then goes to the arm decision (g): the OCCUPIED SLOT is itself a refusal of the arm test (usbh_ptr_arm_ok refuses a mouse pipe while pend_len != 0, whatever free reads), and every refusal sets the held flag (MJ-8.2, Gate 2 attempt 2, C-A): the pipe is HELD (no TD outstanding; the device NAKs and keeps its newest report, MJ-8.2). (The first text of this item said that free < 15 at the arm test made a park open a hold episode, "a park always opens a hold episode": WITHDRAWN, it was false by a race, MJ-8.2: the room test and the arm test each read free, and core 0 can drain between the two reads.) If pend_len != 0 when a mouse report completes (impossible
            with one mouse interface, because the pipe is unarmed while the slot is occupied; possible only with two mouse interfaces, R-USB-PTR-MULTI, or by a defect): the new report is DISCARDED un-fed and pt_lost++ (a
            FAIL in the reader: the stuck-button class is not tolerated).
        (3) FEED: usbh_ptr_hold_poll, on every step, BEFORE it arms any pipe: if pend_len != 0 and free >= 15: copy pend to a stack array and clear pend_len, pt_rep++, am_mouse_report_feed(&mouse, copy, len, cb_mout, ctx)
            (the same call as MJ-6.7 (e): at most three frames, BTN then DX then DY), stage guard, publish (MJ-8.4), pt_unpark++ (after the publisher's result); then the held pipes whose need fits are armed (the arm test sees
            the room the feed left). ORDER: the parked report is fed before any later report of the device completes, because the pipe is unarmed while the slot is occupied (usbh_ptr_arm_ok and hold_poll both refuse a
            mouse pipe with pend_len != 0) and one pipe's completions come in the order they were armed.
        (4) WHAT IS LOST, AND THE BOUND (Gate 2 attempt 2, N-2): nothing THAT THE GLUE HOLDS: the parked report is fed whole, through the converter's residuals like any report. WHAT THE DEVICE FOLDS WHILE THE PIPE IS HELD is not the glue's to keep and is lost: a held pipe has no TD outstanding, the device NAKs and keeps only its newest report (it reports on a change and sends the latest state, not the history), so a press and its release that both fall inside ONE hold window reach the guest as no click at all. The window is the time core 0 does not drain (0.24 s and more, MJ-8.6; rule L reports it), and the same exposure exists for R0573's held keyboard pipe (a key pressed and released inside a hold is not seen). It is bounded by the hold's duration, expected 0 (pt_hold, INFORMATION), and it is not a stuck button: the state the guest ends with is the device's latest. The floor between the park and the feed restates the unit's PREVIOUS word: a delay of the edge,
            never a stuck state. The delay is the time core 0 needs to leave 15 bytes free (16 bytes a call, 28,300 calls a second: R0573 KB-10.2); if core 0 does not drain at all the slot stays occupied under the very
            condition that fills the ring (0.24 s to 0.8 s of no drain, MJ-8.6), which rule L reports. The slot holds ONE report; bound: 9 bytes of state (MJ-4.8).
        (5) EMPTIED WITHOUT FEEDING: at the unmount of the last mouse interface (after which the unit's init has forgotten the buttons), at a disarm, at rule 1's unmount and at DEAD (MJ-6.9, MJ-8.8): pt_pdrop++ if it held a
            report. A report parked before the unplug is never fed after DEV_STATUS(0x00): it would press the buttons the model has just cleared (a ghost press).
        (6) COUNTERS AND IDENTITIES (MJ-12.2, MJ-12.4): pt_park (reports parked), pt_unpark (parked reports fed), pt_pdrop (parked reports discarded at (5)); IP10 (snapshot) the slot's occupancy 0 <= pt_park - pt_unpark -
            pt_pdrop <= 1; IP10b (cross, quiescent) nothing parked at rest; pt_lost == 0 (IP4).
        (7) FAILURE MODES AND THEIR INJECTION (MJ-16.4): FP10 (the ring full: the case INCLUDES a report that releases a held button, parked and fed after the fake core 0 resumes, the model's button word read at the end);
            FP33 (a parked report fed after the unmount: a ghost press); FP34 (the parked report never fed, fed twice, fed late or overtaken: a stuck button or an inverted order); each injected on the PC before an image is
            delivered; the mutants are listed in MJ-13.2.
        (8) WHY A SLOT (the alternative the reviewer named, (b): keep the discard, state the lost button edge, register a row, make the reader print it): a stuck button is the class A1.2 (12)'s release-all and the floor exist
            to repair, and a design that can create one in order to save nine bytes and one test is the wrong trade (Historical Fidelity above Maintainability, Manifest 7.3); the slot adds one test to hold_poll and no K
            rule: hold_poll calls the unit's feed directly (a list change, MJ-5.3, MJ-5.7). [CONV; INF]


9. THE DESCRIPTOR DUMP IN THE LOG (EVERY OTHER CLASS 3/0/0 INTERFACE)
---------------------------------------------------------------------

MJ-9.1  WHAT IS WRITTEN. For each HID interface with cls == {3,0,0} whose report descriptor E15 receives successfully (a request that was made and completed CC_SUCCESS), after the existing HID LEN record
        (usb_enum.c:1256: `usbh_log(USBH_REC_HID, ..., USBH_HID_LEN, len, sum, ...)`), the enumeration writes the descriptor's bytes as RDESC records (USBH_REC_RDESC, appended to the record-type enum): record k carries
        a = (interface number << 8) | k, b = the descriptor's total length `len`, c, d, e, f = bytes 16k .. 16k+15 packed little-endian (byte j of the chunk is (word[j/4] >> (8 * (j % 4))) & 0xFF; bytes beyond len are 0). The
        printer (core 0) prints: `[USBH] rdesc slot=<n> if=<i> off=<16k> len=<b> hex=<2 * min(16, len - 16k) lower-case hex digits>` (one record per line, in k order, nothing but the bytes: no ROM or ADF byte can
        appear, the descriptors are devices'). The BOUND: at most 16 records per interface, i.e. the first 256 bytes; a longer descriptor is printed truncated, and its `len=` (and the HID LEN record's) states the total.
        A descriptor of 49, 123 or 177 bytes is 4, 8 and 12 records. The dump is written by worker-range code (usb_enum.c; usbh_log; usbh_buf8 as the sum loop at :1253-1255 reads it): it forms no table (the formatting is
        core 0's printer), so it is not in the K range. [CONV; REPO]
MJ-9.2  THE DUMP'S OWN CHECK (reader, T-READER): for every (slot, if) whose rdesc records are present and len <= 256, the sum of the printed bytes equals the HID LEN record's `rdsum` for the same interface (the
        existing record prints it, usb_enum.c:1256: the sum of the bytes of the same buffer) and the record count is ceil(len / 16): a mismatch is a FAIL of the dump (an off-by-one chunk, a wrong packing). For len > 256
        the first 16 records are present and the count is 16. [CONV]
MJ-9.3  WHICH INTERFACES: ONLY class 3/0/0 whose request was made (his D1 a: "gli altri joystick ... i byte del descrittore scritti nel log"). Not the keyboard's (3/1/1) or the mouse's (3/1/2), not the named device's
        (no request is made), not a skipped, dropped or STALLed request. The receiver 3151:4011's if1 and if2 and, if it ever appears, 0738:2217's interface are the expected content: they give the next release the
        descriptors that G0 4.3 (b) could not decode from a length and a sum. A host test decodes the printed bytes with am_hid_descriptor_walk at that time (information, HP9, HP10). [OBS; CONV]
MJ-9.4  COST: at most 16 records per interface, at an enumeration only (never in a poll). The log ring holds 256 records (usb_cells.h: logw 8,320 bytes = 128 + 256 x 32) and core 0 drains it as R0568 specifies;
        a burst of the receiver's three interfaces (about 4 + 12 + 2 records) is far below it. A record lost by the ring's own rule is counted by stat.lost (R0568) and the reader shows it. [REPO]


10. CORE 0: THE PAD TABLE, THE DRAIN (UNCHANGED)
------------------------------------------------

MJ-10.1 THE PAD TABLE. On the success path of usb_boot_run, after ctl is filled and BEFORE B8's store-release of ctl.start = 1, beside R0573's tables (R0573 KB-10.1), core 0 (a) walks the stored descriptor ONCE with
        am_hid_descriptor_walk(am_pad_quirk_cpro_desc, AM_PAD_QUIRK_CPRO_DESC_LEN, &map) into a local am_pad_map_t (the same call, on the same bytes, that the RP2040 makes at init: main.c:513-514 [REPO]); (b) stores
        ptt.vid = AM_PAD_QUIRK_CPRO_VID, ptt.pid = AM_PAD_QUIRK_CPRO_PID, ptt.maplen = sizeof(map), the bytes of map into ptt.map (core 0's copy may use memcpy), ptt.state = 1 when the walk returned true and 2 when it
        returned false; then (c) stlr ptt.magic = 0x50545431. On a FAIL path (start = 2) no table is built. No new boot marker is added: the status field's " pd:" tokens are the witness (pd_map). Core 0 may use memset,
        the const table and the walk; none of them is near core 3. [CONV; REPO]
MJ-10.2 THE DRAIN IS UNCHANGED: kbd_input_poll's wire body (R0573 KB-10.2: ldar kbw.wr, at most 16 bytes a call into am_input_bridge_byte, then stlr kbr.rd) reads whatever the tenants wrote; the bridge, the four sinks,
        R0564's menu filter (kbd_input.c:112-120), the port, the boundary and the model are the ones the UART path feeds today. Core 0 knows nothing of tenants. P5 edits no line of kbd_input.c or of the
        field loop. [REPO; R0573 KB-10.3]
MJ-10.3 What the guest does with the events is unchanged and is not P5's to prove: PTR_BTN/PTR_DX/PTR_DY reach the pointing model (am_pointing_post), expanded into quadrature at the field tick (the model, ADR-0034 A1);
        SW_STATE reaches the same model's switch word; the CIA-A fire bits and the JOYxDAT phases are driven from there (R0471, R0472). T-WIRE shows the events and their order are identical to the UART path's; the
        guest's reading of them is the sitting's (his answers, HP4, HP5).


11. IDENTITY, STRUCTURE AND RULE L; THE FROZEN CHECKS AMENDED WHERE THEY LIVE
-----------------------------------------------------------------------------

MJ-11.1 T-ID (MJ-3.6) is the proof of the OFF images; its method is R0566's build_identity script with the base B, as R0573 KB-12.1 and R0568 SPEC 9 apply it; the nm rows gain: no usbh_ptr_ symbol, no ptt member
        reference, no am_mouse_report_ or am_pad_report_ symbol in any image without AMINDS_USB_PTR (the R0573 keyboard image included); the frozen-view check (tests/r0542_frozen_view.py) resolves AM_CORES_USB_PTR OFF with
        no declared patch (the macro begins AM_CORES). [R0573 KB-12.1]
MJ-11.2 RULE L is read on core 0's own code, by R0573 KB-12.2's method applied to the candidate: check_cck_structure.sh --verify and the strict comparison against B's F ELF, SC1 and SC2, recorded at Gate 3. P5 adds
        NO per-line code on core 0 (MJ-10.2), only boot-time code (MJ-10.1): the expected reading is SAME against R0573's candidate. Whatever it reads, boot 1's rule-L row is a CRITERION (MJ-16.3). [CONV]
MJ-11.3 Rule L is lead_min_us >= -5,000 us in every window (R0558) [REPO], measured from the start to the line "[R0564] menu opened" (Spooky Town alone, R0573 KB-17.3), with the keyboard, the mouse and the joystick
        ATTACHED (the floor flowing at 125 frames a second). On the probe image (boot 2) it is never read (R-DM-PROBE-L).
MJ-11.4 R0568 SPEC 10.8 (c) / T-STRUCT-U (g), as R0573 KB-12.4 amended it by name (the reachable set may name the DATA symbol g_usb_cells and no function symbol of the usbh_/usb0_/smp_usb prefixes), holds on the
        candidate's ELF unchanged: P5's boot-time calls (am_hid_descriptor_walk, the table store) are not reachable from enter_one_cck.part.0 or the field loop's hand-overs; Gate 3 reads it.
MJ-11.5 The drain's ELF check (R0573 KB-12.5) and the instruction-forms check are re-run on the candidate and are expected unchanged (the drain is not edited): kbd_input_poll references g_usb_cells and not
        uart0_getc_nb; usbh_kbd_publish contains exactly one stlr and at least one ldar. The shared publisher's SIGNATURE and LINKAGE (MJ-8.3: a two-word struct returned in x0, extern) change, not its instruction forms; usbh_kbd_free, new, is read in the same row (an ldar, no stlr, no exclusive or LSE); the
        literal counts are read again at Gate 3 and recorded. [R0573 KB-12.5]
MJ-11.6 R0566's check row M6 ("no Pi image links a unit", check_usbhid_move.sh:20, :269-289; amended by name by R0573 KB-12.6 for the keyboard's units) is amended by name again: with AMINDS_USB_PTR the image links
        exactly the units and files of R0573's list plus am_mouse_report.c and am_pad_report.c (core 3) and am_hid_descriptor.c and am_pad_quirk.c (core 0) and nothing else of src/hal/usbhid/; without the option M6 holds
        as R0573 left it. [R0573 KB-12.6; REPO]
        [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01: under AMINDS_USB_PAD row M6 is amended by name again: the image also links am_hid_select.c from src/hal/rpi4/ (and am_hid_descriptor.c runs on core 3); M2, M3 and M7 are not amended. (R0576 SPEC OP-13.2; OP-3.7) The text above is left as it was written.]
MJ-11.7 R0568's check_usbh_refusals.sh gains the rows: R0574-1 fires; every R0568, R0572 and R0573 refusal unchanged. [MJ-3]
MJ-11.8 The shipped image kernel8-r0569-shipped.img and the rollback kernel8-r0565-shipped.img are untouched: no default image changes before P6 (AT-2).


12. REPORTING: THE RECORDS, THE COUNTERS, THE IDENTITIES THE READER CHECKS
--------------------------------------------------------------------------

MJ-12.1 Log records, all APPENDED to R0573's enums (existing values unchanged, so earlier captures stay readable): USBH_REC_RDESC (after USBH_REC_EPST); USBH_HID_NAMED (after USBH_HID_SKIP; printed "rd=named"; the
        record names the skipped interface like SKIP); USBH_NOTE_PTT, USBH_NOTE_PTRPROTO, USBH_NOTE_PTSTAGE (after R0573's KBT, KBDPROTO, LED, KBSTAGE); USBH_WHY_PTR (after USBH_WHY_KBD, before USBH_WHY_N). The grammar is
        the existing one (usb_rec_t, usb_cells.h:66-74): in a NOTE, a (uint16) is the SUBJECT printed what=note_name(a) and b is printed n=<b>. Payloads: PTT: n = the value read (hex, as KBT) or 0xFFFF0000 | maplen
        (MJ-4.5); PTRPROTO: n = the interface number; PTSTAGE: n = the stage_n reached. note_name gains "ptt", "ptrproto", "ptstage"; why_name gains "ptr"; the RDESC case prints MJ-9.1's line; the HID case prints
        "rd=named" for the new kind; every existing line is printed byte for byte as today. The err records of E18 for a mouse follow R0568 SPEC 7.2's grammar with step 18. [CONV; REPO usb_cells.h]
MJ-12.2 stat.pt[29]: 0 pt_rep (reports FED to the mouse unit, from the pipe or from the pending slot), 1 pt_short, 2 pt_lost (mouse reports discarded because the slot was occupied: a defect path, a FAIL), 3 pt_fr (frames of
        REPORTS published), 4 pt_floor, 5 pt_stat (repeat frames), 6 pt_defer, 7 pt_drop (mouse frames dropped, edge groups only), 8 pt_hold, 9 pt_prot_ok, 10 pt_prot_stall, 11 pt_prot_fail, 12 pt_mount (attach frames
        published), 13 pt_unmount (detach frames published), 14 pt_skip (mouse interfaces not driven), 15 pd_rep, 16 pd_chg (SW_STATE frames published), 17 pd_lost, 18 pd_drop, 19 pd_hold, 20 pd_mount, 21 pd_unmount,
        22 pd_unsup, 23 pd_named (named skips taken, counted by the worker at E15), 24 pd_other (class 3/0/0 interfaces not driven), 25 pd_map (0 ptt absent or rejected, 1 ok, 2 walk failed; written at init), 26 pt_park
        (mouse reports parked in the pending slot), 27 pt_unpark (parked reports fed), 28 pt_pdrop (parked reports discarded at an unmount, a disarm or DEAD, MJ-8.10 (5)). Every counter COUNTS PUBLISHED FRAMES where it names
        frames (incremented after the publisher's result, MJ-8.4); dropped frames are in the drop counters alone. The counters of the keyboard are R0573's kb[21] (KB-13.2), unchanged: after MJ-8.3 kb_fr and kb_drop count
        the KEYBOARD's frames only, as their names say; kb_wr is still the producer's own copy of the last wr it stored, now stored by whichever tenant published last. [CONV]
        [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01: under AMINDS_USB_PAD stat.px[16] is appended after pt[29] (64 of the 92 bytes left of the 208 reserved); pt[29] is unchanged. (R0576 SPEC OP-13.2; OP-11.2) The text above is left as it was written.]
MJ-12.3 usb0_status_field prints, under the macro, after R0573's " kb:" block and from the SAME stat snapshot: " pt: rep=<pt_rep> short=<pt_short> lost=<pt_lost> fr=<pt_fr> floor=<pt_floor> stat=<pt_stat> defer=<pt_defer>
        drop=<pt_drop> hold=<pt_hold> prot=<ok>/<stall>/<fail> mnt=<pt_mount>/<pt_unmount> skip=<pt_skip> park=<pt_park>/<pt_unpark>/<pt_pdrop>" and " pd: rep=<pd_rep> chg=<pd_chg> lost=<pd_lost> drop=<pd_drop> hold=<pd_hold> mnt=<pd_mount>/<pd_unmount>
        unsup=<pd_unsup> named=<pd_named> other=<pd_other> map=<pd_map>". NO NEW LIVE WORD: every token comes from the one seqlock snapshot that R0573 KB-13.3 already captures at the START of ks_on_status and BEFORE its
        first uart0_puts (the captures-before-puts rule of review_3 M1), so P5 adds no capture and no main.c edit is expected; Gate 3 reads that the printer takes the snapshot's words and no re-read at print time
        (MJ-18.3 (c)). THIS DEPENDS ON A READING OF R0573's CODE, which is not written (Gate 2 attempt 2, N-9): KB-13.3 says core 0 reads "the stat snapshot (the seqlock, retried until stable)" into locals; if R0573's capture block copies the whole 384-byte stat snapshot, the pt and pd words are already in it; if it copies the kb[21] words field by field, main.c gains the reads of the pt and pd words in the SAME block, under the macro, before the first uart0_puts, and MJ-2's row for main.c changes from NONE to that one hunk (a dated note he ratifies, MJ-18.3). [R0573 KB-13.3-13.4]
        [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01: under AMINDS_USB_PAD the line gains " px: ..." after the " pd:" block, from the same snapshot, with no new live word. (R0576 SPEC OP-13.2; OP-11.3) The text above is left as it was written.]
MJ-12.4 THE REGISTRY OF IDENTITIES, in R0573 KB-13.5's THREE KINDS (snapshot: published together in ONE snapshot, exact on every line; live: core 0's own words captured before the first puts, exact; cross: a snapshot
        against a live word or against a later snapshot, an inequality, equality only after quiescence). R0573's I2, I3, I5 are UNCHANGED. The changed and new ones, each with the reason it cannot fail a healthy run:
          IP1  (snapshot; replaces I1) kb_wr == 5 * (kb_fr + pt_fr + pt_floor + pt_stat + pt_mount + pt_unmount + pd_chg + pd_mount + pd_unmount + pd_unsup) (mod 2^32): the producer's two counts agree over ALL tenants (every
               counter counts published frames only; kb_wr is the copy of wr in the same snapshot, R0573 KB-4.6);
          IP1b (cross) as R0573 I1b: (wr - kb_wr) mod 2^32, read signed, is >= 0 (no equality on one line); IP1c (cross, quiescent) as I1c: for L and a later L2 at least 2 s after it, if the SUM of IP1's counters is the
               same on L and L2 then wr(L) == kb_wr(L2) (the derivation of R0573 review_3 N2 applies to the sum: F(t), the count of frames stored, is monotone and every tenant's frames are in it);
          IP4  (replaces I4) on a healthy run kb_drop == 0, pt_drop == 0, pd_drop == 0, pt_lost == 0 and kbd_seq_gaps == 0 (an in-memory link has no loss; MJ-8.5 spends no SEQ value without room, so only an EDGE group can drop and
               a dropped edge is a defect);
          IP6  (snapshot; extends I6) 0 <= pt_mount - pt_unmount <= 1 and 0 <= pd_mount - pd_unmount <= 1 on every line (one mouse, one pad); and, after quiescence (2 s after the line on which a counter last
               changed), pt_mount - pt_unmount == 1 exactly when a mouse is attached, which the reader takes from his answers and the final line, not from a live word (the bridge exposes no mouse-presence word to the
               status line [REPO kbd_input.c]);
          IP7  (snapshot) pd_chg <= pd_rep (a SW_STATE frame needs a fed report) and pt_fr <= 3 * pt_rep (a fed report stages at most three frames); pd_unsup <= 1 per mount of the named device;
          IP7b (cross, the lines' own clock) pt_mount - pt_unmount == 1 on two lines L and L2 at least 2 s apart, with pt_mount equal on both, implies pt_floor + pt_stat is larger on L2 than on L (the mouse's duties are
               running); this is the weak form of IP8 and holds when D is too short for IP8;
               [AMENDED 2026-11-30 by N-5: D here is the TRUE interval (real time), not t(L2) - t(L), which is machine time; see N-5. The text above is left as it was written.]
          IP8  (cross, two lines L and L2 with the mouse mounted on both, pt_mount equal and pt_mount - pt_unmount == 1 on both, D = t(L2) - t(L) in the lines' own clock in seconds, D >= 4): the snapshots are each
               less than 2 s old (one publication period plus at most a poll interval, R0573 review_3 M5), so the true time between them is greater than D - 2 and less than D + 2; the floor's deadline spacing is
               >= 8 ms by construction (MJ-6.5), hence pt_floor(L2) - pt_floor(L) <= 125 * (D + 2) + 1; and a running floor emits about 125 a second less a margin of 20 percent for deferral and the poll, hence
               >= 100 * (D - 2); likewise pt_stat(L2) - pt_stat(L) <= D + 3 and >= D - 4 (once a second by construction). A floor that does not run reads FAIL (FP7), a repeat that does not (FP8). The 100 and the
               20 percent are CONVENTIONS of the reader, chosen to separate "running" (125 a second) from "not running" (0), not measured values [CONV];
               [AMENDED 2026-11-30 by N-5: "D = t(L2) - t(L) in the lines' own clock" and "the true time between them is greater than D - 2 and less than D + 2" assumed that t= is real time; it is MACHINE time, equal
               to real time only at ratio=100. D, in every bound of IP8, is the true interval of N-5 (the sum, over the lines after L up to and including L2, of (t(k) - t(k-1)) * 100 / ratio(k)), widened by the
               rounding of ratio=; the 2 s, the 125 and the 100 are unchanged. The text above is left as it was written.]
          IP9  (snapshot, the reason IP1 is exact, printed by the reader as two sides) every counter that names frames counts PUBLISHED frames and a staged frame is either published or in the tenant's drop counter, so
               for the pad pd_chg + pd_mount + pd_unmount + pd_unsup is the frames the pad's entry points published and for the mouse pt_fr + pt_floor + pt_stat + pt_mount + pt_unmount likewise; the sum of the three
               tenants' sides plus kb_fr is kb_wr / 5 (IP1).
          IP10 (snapshot, the pending slot's occupancy, MJ-8.10) (pt_park - pt_unpark - pt_pdrop) mod 2^32, read signed, is 0 or 1 on every line: a slot holds one report, a report parked is fed or discarded once and no more;
               (Gate 2 attempt 2, N-8: a DEAD snapshot taken inside hold_poll's feed, through the stage guard's usbh_dead, falls after the slot is cleared and before pt_unpark is incremented, so it reads 1 with an EMPTY slot: inside {0, 1}, harmless, and that line is a FAIL anyway (a DEAD, with a ptstage note). It is not a defect of IP10 and is not to be "fixed" by a reader's author.)
          IP10b (cross, quiescent) for lines L and L2 with D = t(L2) - t(L) >= 4 in the lines' own clock and pt_park EQUAL on both: pt_park - pt_unpark - pt_pdrop == 0 on L2 (the snapshots are each less than 2 s old, so the
               true interval exceeds 2 s: a report parked before L and still standing 2 s later with no further park means the feed does not run or core 0 does not drain; derived as IP8's margins are);
               [AMENDED 2026-11-30 by N-5: D is the TRUE interval of N-5, as for IP8 and IP7b. The text above is left as it was written.]
        T-READER injects the skew (a good log whose snapshot lags the live words by up to one publication period reads PASS; the stuck-snapshot case reads FAIL by IP1c; each identity violated by one edit reads FAIL;
        and the floor-rate cases: a log with pt_floor frozen over 8 s reads FAIL by IP8, a log with the floor at 125 a second PASS, a log at 90 a second (a heavily deferred floor) FAIL; and the slot cases: pt_park - pt_unpark - pt_pdrop = 2 FAILs IP10, a parked report standing over 8 s with pt_park unmoved FAILs IP10b, parks all fed PASS). [CONV; INF]
        [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01: under AMINDS_USB_PAD the identities IPX1-IPX5 are added and IPX3 (pd_chg <= pd_rep + px_flush + px_unmount) replaces IP7's first inequality; IP1 counts the flush and recompute frames in pd_chg. (R0576 SPEC OP-13.2; OP-11.4) The text above is left as it was written.]
MJ-12.5 THE READER'S FAIL CONDITIONS and INFORMATION rows are MJ-16.3. The identities above are the reader's own arithmetic; none rests on a live word beyond R0573's I2 and I3.


13. THE HOST TESTS, THE MUTANTS (registered in R0574's own tests/; a release's NEW tests go in its own tests/: Francesco, 2026-09-22)
---------------------------------------------------------------------------------------------------------------------------------------

MJ-13.1 The tests (each a COMMAND of verify and a DEPENDS entry; all host, none on the board; each reuses R0573's and R0568's harnesses by INCLUDING them, never by appending cases to their files):
  T-PTT      core 0's table: the 123-byte descriptor walked into the map (MJ-7.8's field values typed in the test); the cell's layout (offsets, sizes, MJ-4.2), the magic protocol (core 0's order; core 3 DISABLES the
             pad on a wrong magic, a wrong maplen, a state of 2, with the note), the byte copy of MJ-4.6 equal to the struct; usbh_named true for 0x0079:0x181C and for nothing else, false when the magic is wrong.
  T-PADREP   am_pad_report_to_sw on the map of T-PTT against EVERY vector of MJ-7.8, typed (hand-derived), none computed from the unit; the short-report cases; the report-ID case on a SECOND descriptor that declares a
             Report ID (HID Appendix D.1's joystick example, text layer line 3195, read at Gate 3; and a descriptor with bSize-3 (four-byte) items, so that the units' two load-bearing rules are re-proved where core 3 runs them).
  T-MOUSE    the converter on recorded boot reports (3, 4 and 5 bytes; buttons only, motion only, both; the residual and the cap; dx/dy at the clamp 127 and -128; a first report with no button held emits the button word
             once): frames typed from HUT 4.2 and node017F (a positive dx is a positive PTR_DX; a positive dy a positive PTR_DY); the order BTN, DX, DY.
  T-PTR      the glue against R0568's fake xHCI (fake_xhc_u.c, fake_dev_u.c) EXTENDED with: a low-speed mouse behind the TT (mps 4, bInterval 10; scripted reports; STALL, error and timeout answers to SET_PROTOCOL; the
             control model of R0573's keyboard device reused), a Competition Pro that leaves the bus at the report-descriptor request and returns as 0738:2217 (R0568 has the drop model, ADR-0090 U7) and one that does
             not (the replug), a class 3/0/0 interface of ANOTHER device (the receiver's if1/if2 shapes, 177 and 20 bytes, mps 16 and 8), and a non-coherent DMA model for the TRBs (R0568's). The sequences: E15 skipped
             for the named device (rd=named) and asked for every other; E18 for {3,1,2} and never for {3,0,0}; E17 never for a mouse; mount before the first arm; the first frame of the stream is the attach; the floor and
             the repeat from the tick on a fake clock (8 ms and 1 s, the first-run rule, wrap-safe compare); the room tests (a ring pre-filled to every free level from 0 to 14 bytes and above: a mouse report is PARKED, including a report that RELEASES a held button and one that presses, with no frame, no SEQ gap, the pipe held; when the fake
             core 0 resumes the parked report is fed once, in order, before any later report, its BTN frame states the release (frames fed through am_pointing_post: the model's button word is 0 and stays 0 while the floor runs); a pad report
             discarded un-fed; floor and repeat deferred; nothing dropped; edge groups dropped and counted when the ring is full; the slot occupied at an unmount, a disarm, rule 1 and DEAD (no frame after DEV_STATUS(0x00), pt_pdrop);
             a second mouse report completing while the slot is occupied (two mouse interfaces: pt_lost); THE INTERLEAVING OF C-A (Gate 2 attempt 2): the fake core 0 advances rd between the room test and the arm test of ONE report, one read apart (free 14 at the room test, 30 at the arm test): the report is parked, the arm test refuses for the occupied slot, the pipe is HELD and pt_hold counts once; the next hold_poll step feeds the slot once and then arms the pipe, and the stream goes on (the same interleaving at the re-arm after CC_MISSED and after J_EPRESET); the tick returning without a second publication after the stage guard's usbh_dead); the held pipe (ring full, resumed) per kind; unmount, disarm, J_EPRESET, rule 1; DEAD (the order of MJ-8.8: one DEAD snapshot
             with every unmount frame in it); the stage guard; two mice, a mouse and a pad and a keyboard together in every mount order; a mouse DROP does not reset the keyboard unit (MJ-8.3); the refused pad (0x06 once,
             not armed, no unmount frame); a non-named 3/0/0 interface sends NOTHING (a held direction in the pad survives its mount: the mutant that sends 0x06 for it is killed); the descriptor dump (MJ-9: the
             records, the count, the sum identity, the 256-byte bound, a descriptor of 0, 1, 15, 16, 17, 256 and 257 bytes); tagging fakes showing that am_mouse_report_feed's three indirect sites reach only
             usbh_ptr_cb_mout (K8's table); the frames of every sequence fed through am_pointing_post (the model) to show a detach clears the buttons and the switch word (src/machine/am_pointing_model.c is host-testable).
  T-WIRE-P   the wire against the UART path on recorded mouse and pad streams, the form of R0573's T-WIRE: the same HID report scripts, with the floor and the repeat placed at scripted steps, run (A) through the
             RP2040's order of calls (the units into a packetizer into am_input_bridge_byte directly) and (B) through usbh_ptr_* and the ring and kbd_input_poll's wire body; identical events, identical counters,
             identical port records ([BI]); a drop, a gap and a detach scripted; the three families in one stream with ONE SEQ sequence; T-FILTER's cases re-run with pointing events during the menu.
  T-CELLS-P  the ring with three producers' call sequences in every interleaving of whole entry points (no half group, no torn frame, wr a multiple of 5), the shared publisher's returned counts (published, dropped), the keyboard's kb_fr, kb_drop and unit resync done by its entry points from them, kb_wr's meaning.
  T-KBD-R, T-CELLS-R  R0573's T-KBD and T-CELLS RE-RUN UNCHANGED on the candidate (the PTR-ON build, the macro defined), keyboard-only expectations: the proof that the publisher change (MJ-8.3) preserves the keyboard
             (Gate 2 attempt 1, C2). They are R0573's tests run from R0574's verify block; none is edited. WHAT "UNCHANGED" MEANS, EXACTLY (Gate 2 attempt 2, N-6): R0573's test FILES are not edited and their keyboard-only assertions (kb_fr, kb_drop, the unit's resync, the ring's bytes) are the same text and must hold on the candidate. R0573's own text says its T-KBD drives the glue against the fake xHCI with a keyboard device (KB-14.1) and its T-CELLS the ring's protocol and kbt (KB-14.1); neither text says that a test calls the publisher by name, and R0573's code and tests are not written. If Gate 3 finds that one of R0573's tests calls usbh_kbd_publish itself (its signature changes: it returns {published, dropped}) or reads kb_fr through the publisher alone, it cannot run unedited: the resolution is a thin TEST-LOCAL WRAPPER in R0574's own tests/ that restores the old call shape (the wrapper adds what the keyboard's entry points add after the call: kb_fr, kb_drop and the unit's resync), NOT an edit of R0573's file, and a dated note he ratifies (MJ-18.3). [INF]
  T-ID       MJ-11.1; the OFF images cmp-identical, the nm rows. T-K-ELF: check_usb_worker.sh with the lists of A4.2 and its --selftest (MJ-5.9). T-K-NAMES (R0573 KB-5.5): usb_ptr.o's undefined symbols name nothing of the
             port, a model, the menu, the bridge, am_hid_descriptor_ or am_pad_quirk_. T-DRAIN: R0573's, re-run on the candidate. T-STRUCT: MJ-11.2 and MJ-11.4.
  T-READER   tests/target/read_s3b.py on recorded and injected logs: every foreseen failure of MJ-16.4 injected as one edit of a good log, the verdict printed and equal to the table's, and the reader's false-FAIL
             guards (the snapshot skew; the floor-rate margins; both "lost/defer" information rows; the replug sequence with a second mount).
MJ-13.2 The mutants of the new code (R0536/R0568's form; each must be killed, a survivor argued): the stlr of wr issued before the data stores (via the shared publisher: R0573's mutant, re-run); the room test removed from
        the report path (feed without room) and from the tick; the room threshold of a kind changed (15 -> 5, 5 -> 15); the arm test's kind table swapped; the tick called from usbh_ptr_report (a completion); the first-run
        rule removed; the floor's period 8 ms -> 80 ms; the repeat's 1 s -> 10 s; SET_PROTOCOL sent to {3,0,0} or never to {3,1,2}; SET_IDLE sent to a mouse; the STALL of E18 driving the mouse anyway; the named skip
        removed, or made unconditional of the magic, or made to add the device to the learned list; the named test comparing the wrong half; the pad's SW_STATE sent per report (no "only on change"); SW_STATE(0) sent at
        unmount; DEV_STATUS 0x06 sent for a non-named 3/0/0 interface; the refused pad armed; the second pad interface decoded; the shared publisher calling am_hid_report_init on a mouse drop; usbh_ptr_dead after
        usbh_publish in usbh_dead; the dump's chunk off by one, the byte order swapped, the bound removed; the copy bound of 8 or 64 removed; the pad's map copied without the maplen test; ptt's magic test removed; a unit callback pointer
        replaced by a non-glue function (K3); the mouse's unmount not called on disarm; the mouse tracker shared with the keyboard's (an unplugged mouse emits STATUS detached); the publisher counting kb_fr or kb_drop for another tenant's frames; the P5 stage guard resetting the keyboard's unit, or usbh_kbd_stage_guard calling am_hid_report_init; the parked report never fed (a release left standing); the parked report fed before the room test; the mouse pipe armed while the slot is occupied (the device's next report overtakes); the slot overwritten by a second report; the slot not emptied at an unmount (a ghost press); the slot fed from usbh_ptr_report; the tick continuing after usbh_dead; the arm refusal for the occupied slot not setting the held flag (the pipe left neither armed nor held after the interleaving of C-A: killed by T-PTR's case and by FP34's signature); the tick called without the second S.phase test after hold_poll's usbh_dead (N-1). The list is final at Gate 3; the tool is
        mutate_usbptr.sh in R0574's tests/.


14. ACCEPTANCE (final at Gate 1; revises the Release Document's proposal)
-------------------------------------------------------------------------

AT-1  ADR-0090 Amendment A4 and ADR-0093 Amendment A1 RATIFIED by him after a blind Gate 2 and before any code (his D1 a is the rule 2 text's authority; the rest is the session's choices he ratifies).
AT-2  With AMINDS_USB_PTR=OFF every image of MJ-3.6 (the R0573 keyboard image included) cmp-identical to B (kernel8.img and ELF); no default ELF holds a pointing wire symbol (T-ID).
AT-3  Rule L on core 0: check_cck_structure.sh --verify and the strict comparison read and recorded (MJ-11.2); R0568's clause (c) holding as R0573 amended it (MJ-11.4); boot 1's rule-L row is a criterion.
AT-4  The option builds; R0574-1 fires; check_usb_worker.sh with U1-U12, K1-K9 as A4.2 extends them and its --selftest, the den and flip scans, the drain checks, check_rpi4_boot_image.sh and check_usbhid_move.sh
      (M6 amended again) pass on the candidate's ELF.
AT-5  T-PTT, T-PADREP, T-MOUSE, T-PTR, T-WIRE-P, T-CELLS-P, T-K-NAMES, T-DRAIN pass and R0573's T-KBD and T-CELLS re-run unchanged on the candidate pass; every foreseen failure of MJ-16.4 is injected on the PC and shown distinguishable, or declared NOT SEPARABLE in advance (FP5,
      FP6, FP9, FP18, FP28, FP29 are declared there; FP1-FP34).
AT-6  The mutants of MJ-13.2 killed (survivors argued); the frozen checks amended where they live.
AT-7  The full verify, VERIFY_EXIT=0, on a fresh clean clone of the code commit, alone under the timing lock (/home/francesco/aminds-build/.timing.lock).
AT-8  S3b (his), read by read_s3b.py (MJ-16.3): the reader prints PASS: the mouse moves the pointer in the right directions and its buttons act; the joystick moves and fires in the title as on the RP2040;
      unplugging each leaves nothing held; the Competition Pro, COLD-PLUGGED before power-up (the log itself says so: MJ-16.3's cross-check), keeps 0079:181C from the first enumeration and through a replug on another socket
      (HP2); rule L holds on Spooky Town with the three devices attached up to "menu opened" (criterion); the drain figure with the floor (information). A COLD BOOT IN WHICH THE COMPETITION PRO SWITCHES IDENTITY ANYWAY
      (HP2 REFUTED: a dev record with vid 0x0738, FP21) IS A FAIL OF P5, even if replugging it restores the joystick (Gate 2 attempt 1, C4, decision D-3, ratified with the texts): a joystick dead on the first enumeration of
      every boot is what ADR-0090 A4.1 item 6 (d) rejects as worse than the RP2040 today, and his N4 a requires the joystick; the refutation is recorded as the finding and the next release decides (R-USB-CPRO-CAUSE). An
      INVALID boot is repeated once; a FAIL is the board's answer (a corrective release).
AT-9  Every HP of section 15 recorded CONFIRMED, REFUTED or NOT-REACHED.


15. THE HYPOTHESES (each with its signature, written BEFORE the sitting)
------------------------------------------------------------------------

HP1   SET_PROTOCOL(boot) completes, or STALLs harmlessly, for the low-speed mouse behind the TT. CONFIRMED: pt_prot ok >= 1 on the mouse that moves; REFUTED: a STALL on the mouse that should move (note ptrproto,
      pt_skip 1) or a failure with abandon (pt_prot fail 1).
HP2   With rd=named on the FIRST enumeration after a COLD plug the Competition Pro stays 0079:181C for the whole session and across a replug. CONFIRMED: an hid record "rd=named" for it at its first enumeration, no dev
      record with vid 0x0738 (any pid) in the whole boot, no rdesc record for it, no connect-change on its own hub port that no disconnect on that port preceded. REFUTED (a FAIL of P5, AT-8): any dev record with vid 0x0738
      (FP21: S2b #35), or FP14's signature (a "rd=dropped" record for it, S2b #30). [The first draft's "no 'gone' with reason detach before his unplug" is DELETED: his unplug is not in the log's clock and a self-switch and
      an unplug both give "gone ... detach" (S2b #31 and #48); Gate 2 attempt 1, C5.]
HP3   The stored descriptor's 9-byte report arrives on the Pi as on the RP2040 (endpoint mps 64, 9 bytes). CONFIRMED: pd_rep > 0 and the pipe record's last length 9 (the epst record); REFUTED: another length.
HP4   The joystick moves and fires the guest in Shinobi as on the RP2040. CONFIRMED: his answer and pd_chg > 0.
HP5   The mouse pointer follows the hand in the right sense at CPI 1000 and the buttons act. CONFIRMED: his answers; "feel" is information (the CPI convention).
HP6   Core 0's drain with the floor costs no more than the UART's (information, R0573 HK6's form: the probe's "drain" slot with the floor flowing against R0573's recorded figure and the UART's).
HP7   Rule L holds on Spooky Town with the three devices attached up to "menu opened": lead_min_us >= -5,000 in every window; throttled 0.
HP8   Unplugging the joystick or the mouse leaves nothing held in the guest (his answers; dm_orphan 0; the final counters).
      [AMENDED 2026-11-30 by N-5: HP8 is split. HP8 joystick (his a7 si, dm_orphan 0) and HP8 mouse: CONFIRMED only if his a8 is si AND pt_unmount >= 1 in boot 1 (the mouse was unplugged in the log); NOT-REACHED otherwise,
      and when his a8 is "na" (he did not do the step) it is NOT-REACHED, recorded as the named risk R-USB-PTR-UNPLUG-BOARD, never a FAIL and never an INVALID. The text above is left as it was written.]
HP9   (information) a class 3/0/0 interface other than the named device's delivers its descriptor in the log (rdesc records whose sum equals rdsum), and, if 0738:2217 appears (FP21), its descriptor is read from the
      log and the walk's verdict on it is recorded by a host test after the sitting.
HP10  (information) the receiver 3151:4011's interfaces if1 and if2 are or are not accepted by am_hid_descriptor_walk, read from their printed descriptors after the sitting: it decides whether his question E1's
      option b would have mis-driven them.


16. THE SITTING S3b AND EVERY FORESEEN FAILURE
----------------------------------------------

MJ-16.1 WHAT THE PC DECIDES (so the board is asked only for the rest, his rule): the descriptor's decode and the pad's switch word (T-PADREP), the converter (T-MOUSE), the table's protocol (T-PTT), the glue's sequences,
        STALLs, timeouts, removals, DEAD, the held pipes, the room tests, the floor and the repeat on a fake clock (T-PTR), the wire against the UART path (T-WIRE-P), the rule set (T-K-ELF), the OFF images (T-ID), the
        reader on every injected failure (T-READER). What only the board knows: the devices' real behaviour (HP1, HP2, HP3), the guest's reading of the pointer and the joystick (HP4, HP5, HP8), the drain's cost (HP6),
        rule L (HP7), the dump's content for the receiver's interfaces (HP9, HP10).
MJ-16.2 THE BOOTS (his table form; ONE visit, TWO boots; the Italian sheet is docs/gate1/sitting_plan.md; sha256 of each image at Gate 3). The devices: the keyboard receiver, the wired Logitech mouse 046d:c05a, the
        Competition Pro; the Pico plugged and idle. The sockets are S2b's map (R0568's S2b record: upper blue = hub port 1, upper black = 3, lower black = 4, lower blue = 2): the mouse upper blue, the receiver upper black,
        the Competition Pro lower black, COLD-PLUGGED, that is plugged BEFORE the power is applied (HP2: the first enumeration of the boot is the one rule 2's named device exists for).
  | boot | kernel (folder)                                                                          | log name          | to verify |
  | 1 | kernel8-r0574-s3b-f/ (AMINDS_USB_HOST + USB_KBD + USB_PTR, the shipped configuration, drives off)   | r0574_s3b_f.log   | cold boot with the three devices in: Spooky Town in DF0: rule L in every window up to "menu opened" (criterion); then, IN THIS ORDER: F12, the Workbench 1.3 diskette (his own or the copy of R0470's form, MJ-16.2a), Ctrl-Amiga-Amiga: the pointer moves in the four directions, the left button selects an icon, the right button opens the menu bar, the pointer stops when the hand leaves the mouse; F12, the joystick title (Shinobi, as R0565), Ctrl-Amiga-Amiga: the joystick moves and fires; unplug and replug the joystick on ANOTHER socket (the lower blue), play again; unplug the mouse with a button held, replug; his answers |
  | 2 | kernel8-r0574-s3b-p/ (the same with AMINDS_CORE0_PROBE)                                  | r0574_s3b_p.log   | Spooky Town only: the probe's "drain" slot with the floor flowing, against R0573's figure and the UART's (information); the counters sane; no rule-L criterion (R-DM-PROBE-L) |
        Rollback: kernel8-r0569-shipped (and kernel8-r0565-shipped). No third boot. If R0573's sitting S3a is still pending when both image sets exist the two may join one visit (his choice at Gate 4; the images
        differ: S3a's has no pointing glue). The titles come from /aminds/disks on his card, never copied into the repository. [G0 8.2; R0573 KB-17.2]
MJ-16.2a THE WORKBENCH DISKETTE: Workbench 1.3 of his card (the mouse works on it: the image reads the mouse); no prepared copy is needed (R0573 D4 a was for a keyboard-only image). The joystick title is Shinobi as
        R0565 boot 1 (his "tutto ok", the "today": R-DM-JOY CLOSED); Bubble Bobble (R0472) is the alternate; the sheet names the diskette he has. [REPO; G0 8.2]
MJ-16.3 THE READER (tests/target/read_s3b.py, R0574's own; criteria written before the sitting, each cause injected on the PC, MJ-16.5):
  INVALID (not a reading; the same boot repeated once; a second INVALID stops and he is told): no "[USBH] boot start=" line; two "=== Aminds IMAGE" lines (the board rebooted); the banner lacks " usb-host=on usb-kbd=on
    usb-ptr=on"; a wrong sha in the banner; capture late (the banner or an initial SD line missing); the log ends before two minutes without FATAL; the log unreadable (exit 2); the Competition Pro was not plugged
    before power-up (his answer to the sheet's first question "il joystick era collegato prima di accendere si/no" = no: HP2 not read) OR THE LOG CONTRADICTS HIS "si" (the log-side cross-check, Gate 2 attempt 1, C5: the Competition Pro's FIRST dev record (vid 0x0079 pid 0x181c) belongs to a hub port whose first `port hub=<s>.<p> ev=connect` record lies later than 2,000 ms after the `hub t=` record of that same hub (slot <s>, the CPro's parent): a hot-plug, not the hub's own first port scan. THE ANCHOR IS ABSOLUTE (Gate 2 attempt 2, N-4): an earlier form, "later than 2,000 ms after the boot's first connect", could read a boot in which ALL the devices were plugged late as cold (its first connect is itself late), and HP2 could then read CONFIRMED for the wrong reason; the hub's own record does not depend on the other devices. In S2b the hub's record is #7 `hub t=126 slot=0` and the three first connects follow at #10-#12, t=234, 235, 236, that is 108-110 ms after it; a hand cannot plug a cable into a running board in two seconds: the 2,000 ms is a CONVENTION of the reader, wide against the one and narrow against the other, not a measurement. If the CPro has no hub parent (no `hub t=` record for its parent), the cross-check is not applied, and it can then never read CONFIRMED wrongly: it is one-sided, it can only raise INVALID); his answers "ho mosso il mouse" or "ho mosso il joystick" = no (the pt_rep and pd_chg rows below cannot then be read: Gate 2 attempt 1, N8); the swap's log line does not name the sheet's diskette, or no reset follows
    the swap; his answer "il titolo del joystick e' partito si/no" = no with the devices otherwise healthy (the diskette or the order, not the wire).
  FAIL (valid and failed: not repeated): "dead" or FATAL or "WARNING flip-mbox"; boot 1: any of R0573's FAIL rows for the keyboard that still apply (the keyboard is attached: kbd_present false at the end, kb_rep == 0
    ... kb_drop > 0, dm_orphan > 0, stk > 4,096, rule L violated before "menu opened"); pt_mount - pt_unmount != 1 on the last line, or pt_rep == 0 (the mouse that he moved); pt_prot ok == 0 on the mouse that moves (HP1);
    pt_short > 0 (a boot mouse's report is at least 3 bytes, HID B.2); pd_map != 1; no hid record "rd=named" for 0x0079:0x181C at the FIRST enumeration of the boot (the named rule did not act: FP14, FP15); any dev record with vid=0x0738 (HP2 REFUTED: FP21); pt_lost > 0 (a mouse report lost to an occupied slot, MJ-8.10); IP10 or IP10b violated; pd_rep == 0; pd_chg == 0 (the stick that he moved); pd_unsup > 0;
    pd_drop, pt_drop, kb_drop > 0 or kbd_seq_gaps > 0 (IP4); any of I2, I3, I5, IP1, IP1b, IP1c, IP6, IP7, IP7b, IP8, IP10, IP10b violated; the dump's identity MJ-9.2 violated; a "note what=ptt"; a "note what=ptstage"; a DEAD why=ptr; his
    answers: "il puntatore segue la mano in tutte e quattro le direzioni" = no; "il tasto sinistro seleziona un'icona" = no; "il tasto destro apre la barra dei menu" = no; "il puntatore si ferma quando lascio il mouse" = no;
    "il joystick muove e spara in Shinobi" = no; "staccando il mouse con un tasto premuto non resta niente premuto" = no; "staccando il joystick non resta nessuna direzione" = no. Boot 2: banner and counters sane only.
  HP2 ROW (its own verdict, MJ-16.6): the reader lists every dev record with vid=0x0738 and every `port` connect record on the Competition Pro's own hub port (the parent of its first dev record) with no `ev=disconnect` on that
    port since its previous connect (S2b #29 against #47). ANY dev record with vid=0x0738 is HP2 REFUTED = a FAIL (a connect record with no preceding disconnect, followed by a "gone" of its slot, is the same event and is
    printed as its evidence). The first draft's row asked for a "gone ... reason=detach" before his unplug, which the log cannot give (C5): deleted. [OBS s2b_usbh_records.txt #29-#35 and #47-#48]
  INFORMATION (never a FAIL): pt_park, pt_unpark, pt_pdrop, pd_lost, pt_defer, pt_hold, pd_hold (expected 0; a nonzero value says core 0 stalled, with no SEQ gap and, for the mouse, nothing lost that the glue held (a press and a release inside one hold window fold on the device: MJ-8.10 (4)): MJ-8.5, MJ-8.10); "il puntatore e' troppo veloce / giusto / troppo lento" (the CPI
    convention, R-USB-PTR-CPI); "il tasto centrale" if his mouse has one; the receiver's if1/if2 and any other 3/0/0 rdesc records (HP9, HP10: the content is printed and kept); pd_other; pd_named count; HP6's figure;
    rule L after "menu opened"; the receiver's sleep behaviour.
  S3b VERDICT = PASS when boot 1 is PASS (his answers included) and boot 2 is valid.
        [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01: under AMINDS_USB_PAD the rows "pd_other" and "pd_map != 1" stay; R0576's reader rows are added (a PADCLS verdict that differs from the PC's prediction for a descriptor of at most 256 bytes, and the rest of OP-11.5). (R0576 SPEC OP-13.2; OP-11.5) The text above is left as it was written.]
MJ-16.4 EVERY FORESEEN FAILURE (Gate 3 injects each on the PC before an image is delivered, his rule; "NS" = declared NOT SEPARABLE in advance). Signature = what separates it from its neighbours.
  FP1  mouse SET_PROTOCOL STALLs behind the TT: the fake STALL; pt_prot=0/1/0, note ptrproto, pt_skip=1, pt_rep 0 while xfer > 0, no DEV_STATUS attach for the mouse, the device kept.
  FP2  SET_PROTOCOL error or timeout through the TT: no completion in the bound; err record step 18, one retry, then "gone" reason abandon, pt_prot=0/0/1. Distinct from FP1 (stall, device kept).
  FP3  a mouse report shorter than 3 bytes: pt_short > 0, no frame from it, pt_rep unchanged (distinct from FP1: prot ok).
  FP4  a 4- or 5-byte report (wheel, pan): fed whole; the frames equal the 3-byte report's; pt_short 0.
  FP5  X or Y inverted, or a button swapped (FP6 below): the host test on recorded reports typed from HUT 4.2 and node017F kills the code defect; on the board the log counts frames and cannot show a sign: NS
       from success in the log, decided by his "il puntatore segue la mano in tutte e quattro le direzioni".
  FP6  buttons swapped or the middle button missing: host (the identity mask 0x07); NS in the log (PTR_BTN's word is not printed); his answers (left selects, right opens the menu bar).
  FP7  the floor not running (the tick not called from the poll, or called from a completion): fake clock; pt_floor 0 (or frozen) while the mouse is mounted; IP8 FAILs; distinct from FP8 by pt_stat still moving.
  FP8  the repeat not running: pt_stat stays 0 after 3 s of mounted mouse (the attach frame is counted in pt_mount and the first-run rule emits no repeat at mount: MJ-6.5, MJ-12.2; revision 1 said "stays 1", N7); pt_floor moves; IP8's second half.
  FP9  the pointer drifts or winds up after a burst: the converter's cap (4 * 127 * cpi) on host; NS on the board except by his "il puntatore si ferma quando lascio il mouse".
  FP10 the ring full with three tenants: a fake core 0 that does not drain; a mouse report PARKED (pt_park, pipe held, no frame, no SEQ spent), INCLUDING a report that releases a held button; a pad report discarded un-fed
       (pd_lost); floor and repeat deferred (pt_defer); pipes held (pt_hold, pd_hold); kbd_seq_gaps 0, drops 0, pt_lost 0; on resume the parked report is fed once (pt_unpark), its BTN(0) frame states the release and the model's
       button word ends 0, then the held pipes re-arm and the stream continues with no gap (INFORMATION in the reader, IP10 holds); distinct from FP11 (drops, gaps) and from FP34 (the slot's misbehaviour).
  FP11 an EDGE group dropped (mount, unmount or DEAD with a full ring): pt_drop or pd_drop > 0, and the bridge's kbd_seq_gaps > 0 with its release-all; FAIL by IP4. A held button left in the guest after an
       unmount that dropped is the consequence stated (R-USB-PTR-DROP).
  FP12 two tenants' frames interleaved or a torn frame: the stage per call and the whole-group publication; T-CELLS-P over every interleaving of entry points; kbd_bad_frame > 0 with drops 0 (so not FP11).
  FP13 the shared publisher resets the KEYBOARD's unit on a mouse or pad drop (MJ-8.3's defect): the keyboard holds a key, a mouse edge group is dropped, a keyboard report follows: no spurious MAKE; the mutant
       (publisher calling am_hid_report_init) is killed.
  FP14 the Competition Pro is asked for its descriptor at its first enumeration (the named skip absent or not consulted): the fake pad leaves at the request; hid "rd=dropped cc=6" then dev vid=0x0738; pd_named 0;
       pd_map 1; no rd=named. This is S2b's signature (#29-#35). On the cold sitting it reads HP2 REFUTED. Separable from FP15 by the note.
  FP15 ptt invalid (the magic or the maplen wrong; the cell not written): the fake core 0 skips the table; note what=ptt, pd_map 0, no pad pipe, the named skip NOT taken (the rule is consulted only with the magic,
       MJ-4.3), so the Competition Pro IS asked and leaves (FP14's records follow); the mouse unaffected. Distinct from FP14 by the note and pd_map 0.
  FP16 ptt state 2 (the walk failed on core 0): pd_map 2; the pad pipe refused, one DEV_STATUS 0x06 frame (pd_unsup 1), the pipe not armed (its xfer stays 0), the named skip IS taken (rd=named); the mouse unaffected.
  FP17 the decode wrong (a bit offset, a report ID, the bit order, a bSize-3 item): T-PADREP's typed vectors and the Appendix D.1 and bSize-3 descriptors kill it on the host.
  FP18 a stuck or rotated direction on the board from a mapping or hat-origin error: pd_chg > 0 with a wrong effect in the guest: NS in the log (the log cannot say which direction); his answer; the hat does not move on
       this device (R0472 sitting 1), so a hat error would not even show (R-USB-HATORIGIN).
  FP19 a direction or a fire closed at the unplug: the fake unplug with sw != 0: DEV_STATUS 0x02 and no SW_STATE(0) frame; fed through am_pointing_post the model's switch word is 0 (T-PTR); the same for the mouse's
       button word with DEV_STATUS 0x00; dm_orphan 0.
  FP20 replug on another socket: the lineage rule of R0568 rev 7 (one device, one VID:PID) still reads; pd_named 2, pd_mount 2, pd_unmount 1 before the second unmount; reports after the replug.
  FP21 the pad's identity switches mid-session although it was never asked (the switch by its own cause: R-USB-CPRO-CAUSE): a "gone" reason detach, then a NEW dev record vid=0x0738 whose class 3/0/0 interface is NOT
       the named device (MJ-7.13): pd_other 1, no frame, the joystick silent; rdesc records print ITS descriptor (HP9); a replug restores 0079:181C. INFORMATION for the descriptor, but HP2 is REFUTED and the boot is a FAIL
       of P5 (MJ-16.6, AT-8).
  FP22 a non-named class 3/0/0 interface (the receiver's if1 or if2) sends a frame or takes the pad's place: a held direction survives its mount; no frame; pd_other counts; the mutant that sends 0x06 for it is killed.
  FP23 the three families in one stream: every mount order of (keyboard, mouse, pad) and every interleaving of their reports; ONE SEQ sequence, kbd_seq_gaps 0, no cross-effect (a mouse unplug never emits the keyboard's
       STATUS detached: the shared-tracker mutant is killed).
  FP24 stack over 4,096 (the mouse chain or the pad's decode deeper than the keyboard's): K8's mutant (MK8c) and the painted mark (stk=, HP of R0573 HK5).
  FP25 K-range violations by the new objects (an indirect call outside the units' literal counts, a call into am_hid_descriptor or am_pad_quirk, a table in a unit object, a memset, a function address formed in a
       report path): MK1e-MK8d, each failing its rule alone.
  FP26 rule L fails with the three devices attached: a FAIL (criterion); the probe's slots (boot 2) say where; a corrective release.
  FP27 INVALID classes (MJ-16.3): no boot line, a reboot, a wrong banner or sha, a late capture, a wrong folder, power or cable lost, the joystick not plugged before power-up (his answer, or the log's cross-check against it), the mouse or the joystick not moved when asked (his answers 11 and 12), a wrong diskette, no reset after the swap:
       not a reading; one repeat.
  FP28 the mouse or joystick in the wrong socket, a dead battery, the receiver asleep: NS from a device-side loss; his answers. ("The mouse not moved when asked" was listed here in revision 1 and the reader FAILed on it; it is now his answers 11 and 12, INVALID: N8.)
  FP29 the guest does not read the joystick in the title as the title's own reading (a title that polls the port or the fire button differently): NS for the wire; "si muove e spara" = no with pd_chg > 0 and the
       model's counters sane (kbd_input's fields, steps) is a finding for the title or the model, not the wire (R-DM-JOY's form); INVALID for the wire.
  FP30 the descriptor dump malformed (a chunk off by one, a swapped byte order, the bound removed): the sum identity of MJ-9.2 and the record count read it on the host and in the log: FAIL of the dump; separable.
  FP31 two mice, or a mouse with two boot interfaces, or two pads: shared state (one converter, one pad map): spurious edges; PRE-EXISTING (the RP2040's g_mouse, g_pad_map), shown by a host test, registered
       (R-USB-PTR-MULTI), not fixed.
       [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01: under AMINDS_USB_PAD two pads no longer share state (one slot each, the OR of their words): the pads' part is closed; two mice stay as written (R-USB-PTR-MULTI, mice). (R0576 SPEC OP-13.1; OP-6.4, OP-7) The text above is left as it was written.]
  FP32 the tick's clock: a counter wrap or a stalled worker: the compare is signed (MJ-6.5): a host test at counter values near 2^63 and with a long stall (one floor, not a burst: next = now + period).
  FP33 a parked mouse report fed after the unmount (a ghost press): the slot occupied (the ring pre-filled to free 5..14 bytes: a park with the edge group still fitting; at free < 5 the DEV_STATUS(0x00) group itself drops, pt_drop 1, and the case turns into FP11 with another signature: Gate 2 attempt 2, N-3; a PRESS in the parked report), the mouse unplugged: DEV_STATUS(0x00), pt_pdrop 1, NO BTN frame after it, the
       model's button word 0 (frames fed through am_pointing_post); the mutant that leaves the slot standing at the unmount is killed; distinct from FP34 (pt_pdrop counts the discard) and from FP11 (drops 0).
  FP34 the parked report never fed, fed twice, fed late or overtaken, or the pipe left neither armed nor held after the slot is fed (a stuck button, a repeated edge, an inverted order or a silently dead mouse; Gate 2 attempt 2, C-A, N-7): the fake core 0 resumes: the parked report's frames appear ONCE and BEFORE the next report's; a
       release parked and never fed leaves the model's button word at 1 (the floor re-asserting it): killed by FP10's release case; a slot left standing at rest reads FAIL by IP10b, a slot fed twice by IP10;
       the pipe neither armed nor held after the slot is fed (the arm refusal for the slot not setting held: the interleaving of MJ-13.1 T-PTR, one read apart) reads, on the PC, as no further report completing after the feed (the model's button word and the frames stop) and the held flag clear with no TD outstanding; killed by the mutant "the arm refusal for the occupied slot does not set held" (MJ-13.2); on the board that failure would show as the mouse dead with every counter healthy, which is WHY it is tested here and not left to the reader. HOST-ONLY SUB-CASES (N-7): "fed late" and "overtaken" have no log signature (the reader sees only "left standing" by IP10b and "fed twice" by IP10); their signature is the MODEL's button word and the order of the frames after the resume in T-PTR, which is what "injected on the PC with its signature" means for these two; distinct from FP10 (the ring full, everything in order) and FP33 (the unmount).
  COUNT AND LISTS (the one place; every other text refers here). Failure modes FP1-FP34: 34 foreseen failure modes. NOT SEPARABLE in advance (declared, not injected): FP5, FP6, FP9, FP18, FP28, FP29. Every other row is
  injected on the PC with its signature before an image is delivered.
MJ-16.5 The injections are R0574's own: tests/target/inject_s3b.py with a table printed as R0573's and R0572's are ("N of N" is the form); a reader defect found by an injection is fixed and recorded before the images
        are delivered. The table also carries the reader's false-FAIL guards (T-READER: the snapshot skew, the floor-rate margins, the information rows).
MJ-16.6 THE VERDICT TABLE, decided BEFORE the sitting (the sheet prints it): boot 1 PASS and boot 2 valid -> PASSES, the release goes on (P6); boot 1 FAIL in a rule -> DOES NOT PASS, the rule named, a corrective release;
        HP2 REFUTED (the Competition Pro switched identity although it was never asked: FP21, a dev record with vid 0x0738) -> DOES NOT PASS, WHETHER OR NOT replugging it restores the joystick (his answers are then recorded
        as information): the refutation is the finding, rule 2's named device does not decide the question and the next release must (the sitting measured it); this is the verdict ADR-0090 A4.1 item 6 (d) and AT-8 agree on
        (Gate 2 attempt 1, C4 and D-3: revision 1 passed it "for the joystick's reading", which accepted the very outcome A4.1 rejects); FP14 or FP15 (the named rule did not act) -> DOES NOT PASS (a defect of the code,
        FAIL); INVALID -> repeat once.


17. THE REGISTER (rows this release opens, carries or closes)
-------------------------------------------------------------

R-USB-KBD-RANGE        (R0573's) CLOSED by A4.2: the second tenant joins the K range by list entries; the third range was not needed.
R-DM-JOY               CLOSED (R0565): its "today" is the standard of AT-8.
R-PAD1                 CARRIED: the refusal bit (DEV_STATUS bit 2) which the Pi ignores; P5 sends it for the one refused case (MJ-7.11); a status-line field is pd_unsup, and a consumer of the bit in the model is not P5's.
R-USB-PTR-CPI          (new, informational) the mouse's resolution is a convention (AM_MOUSE_DEFAULT_CPI 1000, owner Francesco; no primary source: a boot mouse states none, HID B.2, G0 2.1). Trigger: his "il puntatore va troppo
                       veloce/piano" (the sheet asks, information) or a release that reads the report descriptor.
R-USB-HATORIGIN        (new, informational) the hat's value-to-direction origin has no primary source (HID 1.11 and HUT 1.7 are silent); inherited from the units; not exercised by the Competition Pro (its hat never moves).
                       Trigger: a pad whose hat is used.
R-USB-CPRO-CAUSE       (new) why the Competition Pro changes identity at its report-descriptor request is not established (association 4 against 4, G0 4.2 (4)); the named skip works around it. Trigger: FP21's signature or a
                       primary source.
R-USB-PTR-MULTI        (new) one mouse converter, one pad map and one switch state, as the RP2040's single g_mouse and g_pad_map; a second mouse or pad gives spurious edges (FP31). Trigger: his use of two.
                       [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01: SPLIT: for PADS it is CLOSED by the per-pad slot and the OR (under AMINDS_USB_PAD); for MICE it STANDS (one mouse converter). (R0576 SPEC OP-13.1; OP-6.4, OP-7, section 19) The text above is left as it was written.]
R-USB-PTR-DROP         (new) a dropped EDGE group (mount, unmount, DEAD) leaves the guest's button or switch word stale until the next packet's gap rule or the next floor (the mouse) or never (the pad has no floor):
                       FP11; expected 0, a FAIL in the reader. Trigger: pt_drop or pd_drop > 0 on any capture.
R-USB-OTHERPAD         (new, from his E1 a) joysticks other than the Competition Pro, read from their report descriptor as the Pico does (his Q6 a "gli stessi di oggi"), are NOT driven on the Pi by R0574; their descriptors
                       are in the log (at most 256 bytes each). His E1 a was given with the price "gli altri joystick arrivano in una release prima della fine della milestone": a Native USB release before the milestone
                       closes uses the logged descriptors (the receiver 3151:4011's two unknown 3/0/0 interfaces read first, HP10). Registered in NATIVE_USB_INPUT_MILESTONE_STATE.md. Trigger: that release, or a second joystick wanted.
R-USB-KBD-STALL        (R0573's) CARRIED and widened: a core-3 hang without DEAD leaves a mouse button or a pad direction down as well as keys (MJ-8.8).
R-USB-RULEL-S2         (carried) read again on the candidate (HP7).
R-USB-HASHUSB, R-XD-USBXD (R0573's, P6's) untouched.
The hypotheses HP1-HP10: hypothesis -> observation at S3b.


18. GATE 3'S ORDER OF WORK, THE CORRECTIONS OWED TO R0573'S TEXT, AND THE READINGS GATE 3 OWES
-----------------------------------------------------------------------------------------------

MJ-18.1 ORDER: (1) the base: cut from main AFTER R0573's freeze-merge (G0 5.3); each cited line re-read at the base and every shift recorded, and the re-base note written (every KB-n.m, K-rule and ADR-0093 D-number this text
        cites is re-read against R0573 AS FROZEN); (2) the tests first: T-PADREP, T-MOUSE and T-PTT need no R0573 code (the descriptor decode, the converter, the cell layout) and may start on current main; the glue's
        tests need R0573's fake and cells; (3) the cell and T-PTT; (4) the glue and T-PTR against the fake; (5) the named skip, the classification and the dump in usb_enum.c; (6) core 0's table; (7) the rule set's lists and its
        --selftest on the ELF; (8) T-WIRE-P, T-CELLS-P, T-DRAIN; (9) T-ID on every OFF image; (10) the reader and its injections; (11) the images (sha256 into the sheet; the structure check's reading written into MJ-11.2's
        record); (12) the mutants; (13) the verify, alone under the timing lock.
MJ-18.2 THE R0573 TEXTS P5 AMENDS BY NAME (each is one line in A4/A1's Amends tables; no behaviour of the keyboard changes): (a) THE PUBLISHER (Gate 2 attempt 1, C2; MJ-8.3): KB-6.6's body and ADR-0093 D7 items 1-2 (the
        publisher returns the published and dropped counts, extern, and no longer counts or resyncs; kb_fr, kb_drop and am_hid_report_init move to the keyboard's four entry points); KB-6.5's guard is NOT edited (the new
        usbh_kbd_stage_guard serves usb_ptr.o only); KB-12.5 (the publisher found by name as an extern symbol; one new row for usbh_kbd_free); A3.1's "The K range" paragraph (three extern non-entry functions of usb_kbd.c, MJ-5.2)
        and U3's sentence read with them; KB-13.2's kb_fr and kb_drop keep their words and now mean, as before, the keyboard's frames; R0573's T-KBD and T-CELLS are re-run on the candidate; (b) KB-6.9 and ADR-0093 D7 item 4: the
        arm decision is per kind and a mouse pipe is not armed while the slot is occupied (MJ-8.2, MJ-8.10); (c) KB-7.1's E18 condition gains {3,1,2} (MJ-6.1; named decision A4-N6, and a row of A4's Amends table: Gate 2 attempt 2, N-5); (d) KB-5.3 K1-K9 and A3.1's lists, and K3's sentence (MJ-5);
        (e) KB-13.2/13.5: stat.pt[29], IP1 for I1, IP4 for I4, IP6 for I6, IP10 and IP10b new (MJ-12); (f) KB-12.6 (M6) (MJ-11.6); (g) KB-9.5 (DEAD) gains usbh_ptr_dead (MJ-8.8); (h) usb_cells.h's block size and the enums of
        KB-13.1 (MJ-4.2, MJ-12.1). Nothing of R0573 is REMOVED.
MJ-18.3 READINGS GATE 3 OWES (a surprise is a DATED NOTE he ratifies, never an edit of a unit or of a check): (a) the K1/K2/K4 readings on the three new objects' machine code: no memset or memcpy from a struct
        clear or copy, no jump table, no .rodata in am_pad_report.o or am_mouse_report.o, the K2 counts of am_mouse_report_feed (3) and _floor (1); (b) the K8 frames of the mouse and pad chains and the acyclicity;
        (c) that ks_on_status's captures cover every token of MJ-12.3 without a main.c edit, which depends on whether R0573's capture block copies the whole 384-byte snapshot or only the kb words (MJ-12.3, N-9); (d) sizeof(am_pad_map_t) (expected 48) and sizeof(usbh_state_t) % 128; (e) the pipe record's room for pk without
        changing its size (or the one assertion that moves); (f) the exact line of E18's loop and E16's mount call after R0573's code (the places named in MJ-2 are the intent); (g) the compiler's treatment of the
        signed 64-bit counter compare of MJ-6.5; (h) the structure check's reading (MJ-11.2); (i) the err-record step 18's grammar for a mouse; (j) that the stat words fit (116 bytes of 208) and the offsets; (k) that usbh_pub_t is returned in x0 (no memory, no memcpy, no helper call) and that usbh_kbd_publish, usbh_kbd_free and usbh_kbd_stage_guard are global symbols no worker-range function references; (l) the pending slot's compiled form: no memcpy from the 8-byte copy (a byte loop, K5's flag), the slot in usbh_state.
MJ-18.4 CORRECTIONS OWED (a comment only, no behaviour): none in P5's own code. The Gate 0 record's citation "Appendix G, PDF p.78" is corrected in the Gate 1 record (printed p.78 = PDF p.88), and Gate 0's P14 ("SW 0 frame
        then DEV_STATUS 0x02") is corrected in MJ-7.10; the records are history and are not edited.


19. THE INHERITED CONVENTIONS, NAMED (so that nobody reads them as sourced)
---------------------------------------------------------------------------

MJ-19.1 THE HAT'S ORIGIN ("0 is up, increasing clockwise", am_pad_report.c:52-58): [INHERITED] no primary source (HUT 1.7 4.3, PDF p.40, gives the hat a null state and four switches and no value-to-direction map;
        HID 1.11 is silent: G0 2.2); not exercised by the Competition Pro (R0472 sitting 1); owner Francesco, reversible with one word (the unit's header). Row R-USB-HATORIGIN.
MJ-19.2 THE MOUSE'S CPI (AM_MOUSE_DEFAULT_CPI 1000, am_mouse_report.h:46-58): [INHERITED] a declared convention, owner Francesco; a boot mouse states no resolution (HID B.2). Row R-USB-PTR-CPI. 200 counts per inch is
        the Amiga's [AHRM node0181].
MJ-19.3 THE QUARTER-TRAVEL THRESHOLD (C-PAD2) and the "first two buttons in descriptor order" (C-PAD1): [INHERITED] his, 2026-10-03 ("continua"); the Competition Pro's stick is digital on X and Y (R0472 sitting 1 [OBS]).
MJ-19.4 THE PORT PAIR (AM_PTR_PORT 0, AM_SW_PORT 1): [INHERITED] declared in am_pointing_model.h, owner Francesco; the AHRM names both ports and fixes neither (node0109, node017E). The fire-bit resolution of node010C's
        prose dissent: [INHERITED] RESOLVED at R0471 on five witnesses.
MJ-19.5 BUTTON NAMES: bit 0 = left, bit 1 = right, bit 2 = middle: [INHERITED CONV, R0473]; HUT 1.7 gives Button 1 as the primary button; the AHRM puts left on pin 6 (node0182).
MJ-19.6 THE ROOM NEEDS (15, 5), THE 100 AND THE 20 PERCENT OF IP8, THE COPY BOUNDS (8, 64), THE DUMP'S 16 RECORDS: [CONV] of this text, each with its derivation above; none is a source.


20. OPEN POINTS
---------------

MJ-20.1 O1 ADR-0090 A4 (the named device and the K lists) and ADR-0093 A1 (the tenants, the arm test per kind, the room tests, the duties on the wire, DEAD, the identities) are DRAFTED: docs/adr_0090_a4_draft.txt,
        docs/adr_0093_a1_draft.txt; their Amends tables are those of the drafts. They go to the blind Gate 2 (attempt 2 on revision 2 / draft 2: done, PASS WITH CHANGES, docs/gate2/review_2.txt; this text is revision 3 and the drafts are A4 draft 3 and A1 draft 3) with this text and are then his to ratify, BEFORE ANY CODE. The letter A4 is taken because R0573's amendment is A3;
        if R0573 is not merged first, or another amendment lands, the letter and the text's citations change (a header note of each draft).
MJ-20.2 O2 HIS QUESTION E1 IS ANSWERED: a, "solo Competition Pro (Recommended)" (docs/gate1/risposte.md). The text is written under a (MJ-7.12). For the record of the choice, under b the changes would have been: MJ-7.4 and MJ-7.12 (a class 3/0/0
        interface of any device is a candidate pad pipe; its map is walked on core 3 at E15's completion from the control buffer, before the next request reuses it, into a per-interface map, one pad state, and a second pad is
        not driven); am_hid_descriptor.o joining the K range (K1's list, K2's budget (none), K4, K5, K8's frames); MJ-5.6 and MJ-5.8; DEV_STATUS 0x06 for a refused pad becoming general and the receiver's interfaces (HP10) a real
        hazard; T-PTR gaining the receiver's descriptors; Gate 2 redone for those clauses. The price of a, accepted by him, is R-USB-OTHERPAD (MJ-17). The Recommended a is the smaller correct change (Manifest 6.5).
        [Amended by R0576 (ADR-0090 A5, ADR-0093 A2), RATIFIED by Francesco 2026-11-30 ("a: ratifico (Recommended)"); placed 2026-12-01: his E1 a stands for R0574; R0576 pays its price (R-USB-OTHERPAD) by a design that differs from the b recorded above: the walk runs on core 3 on a projection made by the Pi-only piece am_hid_select, into a scratch map, one slot per driven pad, several pads OR-summed. (R0576 SPEC OP-13.2; OP-4, OP-5, OP-6) The text above is left as it was written.]
MJ-20.3 O3 THE DECISIONS THAT ARE HIS, NAMED (so that the ratification sheet lists them; each is stated plainly, with its reason, in ADR-0090 A4 or ADR-0093 A1, section "DECISIONS PUT TO HIM BY NAME"): (i) the K range's second
        tenant is a change of the LIST, not of the contract (MJ-5.1; the trigger of the milestone's escalation, "a third range or a changed K rule meaning", is not hit; A4.2); (ii) the named device in a ratified rule, with its
        one conditional "consulted only when ptt carries its magic" (his D1 a; A4.1; Gate 2's D-2); (iii) the acceptance: a cold boot in which the Competition Pro switches identity anyway is a FAIL of P5 (AT-8, MJ-16.6; A4.1 item 9;
        D-3); (iv) the floor and the repeat carried for the mouse on the in-memory wire (MJ-6.5; A1.4 item 1; D-4); (v) the pad carries neither timed duty (MJ-7.14; A1.4 items 2-3; the words W8; D-5); (vi) the shared publisher's
        change in full and the packet-contract words W9 (MJ-8.3; A1.3; D-6); (vii) the mouse's pending slot (MJ-8.10; A1.2 item 2; C1, D-7); (viii) the inherited conventions the texts carry and he owns: the mouse's CPI 1000, the
        hat's origin, the quarter-travel threshold and the first-two-buttons rule, the port pair (MJ-19; D-8); (ix) the price of E1 a (R-USB-OTHERPAD); (x) THE MOUSE'S SET_PROTOCOL: the mouse is driven only if its SET_PROTOCOL(boot) completes, a STALL is not retried, and one transient fault behind the TT, reflected as a STALL, can silence the mouse for the whole session (MJ-6.3; ADR-0090 A4-N6; Gate 2 attempt 2, N-5); a corrective release may add one retry on STALL to both E18s.
MJ-20.4 O4 The question E1 is ANSWERED (his a, docs/gate1/risposte.md); it went through the question check before it reached him (docs/gate1/question_check_gate1.txt) and was put as corrected, with one sentence added to
        option a's price that the check's text did not carry (recorded in risposte.md). Revision 1's line "E1 not yet through the check" is withdrawn.
MJ-20.5 O5 The sitting's diskettes: the Workbench 1.3 of his card and Shinobi (or the alternate) are read in place from /aminds/disks; no ADF byte enters any evidence or the repository. Their names go into the sheet at
        Gate 3.
MJ-20.6 O6 R0574's Gate 3 re-bases on R0573 as frozen (MJ-18.1); if R0573's Gate 3 finds that the units' objects need a flag or a clause the K lists inherit, R0574's text gains it by a dated note.


21. DATED NOTES AFTER RATIFICATION (annotations at the end; the ratified text above is NOT edited)
---------------------------------------------------------------------------------------------------

N-1 (2026-11-29, Gate 3 re-base, Sonnet 5.5; "Fixed, not worked around"). R0573 is FROZEN and merged (merge b7e27f4c; main 770167b9; main merged into r0574-gate0 as f3ff88b2, no conflict).
    Facts changed by R0573 and R0572 since this text was written: (a) the shipped image and the sitting's rollback are kernel8-r0572-shipped.img (sha256 6366562ab379e8d2...), not r0569 / r0565 (MJ-3.8's
    reference, MJ-11.8, the sitting plan): the run sheet names r0572; (b) check_cck_structure.sh's base is R0572's F Spooky image; (c) R0573 needed ONE declared patch in the frozen view (the seventeenth layer,
    R0573_DECLARED, for src/hal/rpi4/CMakeLists.txt), so MJ-11.1's "with no declared patch" is expected to read otherwise for R0574's CMake lines; Gate 3 records what it finds; (d) R0573's reader lesson (the
    guest's reset rewinds the status window: "MACHINE TIME REWOUND (reset)" lines) binds read_s3b.py, whose boot length is the sum of the segments.
N-2 (2026-11-29, STOP at Gate 3's step 1: a ratified-text conflict found by re-reading R0573 AS FROZEN; reported to Francesco before any code). R0573's Gate 3b (its N-8) made core 0 NOT read the wire
    until kbd_input_init has run (kbd_input.c g_wire_live): before that, the ring is undrained, where this text (MJ-8.5, MJ-8.6) assumes core 0 drains from hal_wait_cb throughout and reads "a full ring" as a
    stall that rule L would report. The window is the boot's prints, the storage listing and the diskette load (storage loaded stop=1,062,690 us alone, r0573_s3a_f2.log line 160), so at least about 2 s
    after "[USBH] boot start=1" [ESTIMATE: no capture prints the instant of kbd_input_init]. In that window the mouse tick (MJ-6.5) emits the floor at 125 frames a second = 625 bytes a second into a 512-byte
    ring: from the mouse's mount (S2b: about 0.51 s after the USB start) the ring is FULL about 0.8 s later (about 1.3 s), and the floor then defers (MJ-8.5 (c)) while it leaves free < 5, as designed. The
    EDGE groups (the keyboard's and the pad's attach frames, 5 bytes each, no room test: MJ-8.5, MJ-8.4) after that instant are DROPPED with their SEQ spent: pd_drop or kb_drop > 0 (a FAIL, IP4), the bridge's
    gap rule clears the guest's state, and a dropped DEV_STATUS(0x03) leaves the joystick dead (sw_present false; the pad has no repeat, MJ-7.14) until a replug. S2b's enumeration times (ms from the USB start:
    mouse 513, keyboard receiver 767, the Competition Pro 1,534 with the descriptor request, about 1,26x without it) put the pad's mount at about the instant the ring fills: no margin worth the board's time.
    A FIX CHANGES RATIFIED TEXT (MJ-8.5 (c), (d); ADR-0093 A1) and is therefore his: see docs/gate3_record.txt section 2 (options a, b, c).

N-3 (2026-11-29, Gate 3 step 1; RATIFIED 2026-11-29: his "a: ratifico (Recommended)", docs/gate3/risposte.md; nothing above is edited). His answer to N-2: "a: riserva 10 byte (Recommended)" (docs/gate3/risposte.md).
    The analysis, the bound, the ADR-0093 A1 annotation, the tests, the reader rows and the line-by-line self-check are in docs/gate3/n3_reserve_note.txt; the normative wording of the SPEC changes is, exactly:
    (1) MJ-8.5 (c) and (d): the floor and the repeat need free >= 15 (PTR_TIMED_NEED = 5 for the frame + PTR_EDGE_RESERVE = 10 for the edge groups of two tenants), else DEFERRED (pt_defer++; the deadline is not
        advanced); free is read at the top of EACH test (a tick that publishes the floor reads again for the repeat). Every other number of MJ-8.5 and MJ-8.2 (15 mouse report, 5 pad report, arm needs 15 / 5 / 100)
        is unchanged.
    (2) MJ-8.5's consequences: "pt_park, pt_unpark, pd_lost and pt_defer are expected 0" reads "expected 0 after kbd_input_init; in the first status line of a boot pt_defer is > 0 and pt_hold, pd_hold and kb_hold
        are 1 by design: core 0 reads nothing before kbd_input_init (R0573 N-8) and the floor stalls the ring at 12 free bytes about 0.8 s after the mouse's mount". The sentence on the EDGE groups gains: "before
        kbd_input_init the floor and the repeat leave free >= 10 (12 in practice, free being 2 mod 5 while rd is 0): room for TWO edge groups; a third edge group, a pad SW_STATE group or a keyboard group that took
        the room first can still be dropped, and a dropped edge is a FAIL (IP4)".
    (3) MJ-8.6: a full ring "which rule L would already have reported" is true after kbd_input_init only; before it the stall is by design (the machine is not running, rule L does not exist yet).
    (4) MJ-6.5 gains: "Both duties are subject to MJ-8.5's room tests at the threshold 15."
    (5) MJ-13.1 T-PTR: the pre-filled ring levels run from 0 to 19 bytes and above; the floor and the repeat each tested at free 22, 17, 12, 7 and 2; the NEW CASE T-PTR-PRE (a fake core 0 that reads nothing from the USB
        start to a scripted kbd_input_init at about 2.2 s, S2b's order and times for the three devices, and the orders pad-keyboard-mouse, keyboard-pad-mouse, mouse-pad-keyboard; ASSERT both attach frames published,
        kb_drop = pd_drop = pt_drop = 0, free 12 at the stall, then no SEQ gap after the drain, the bridge present, the model's switch and pointer devices attached, both held pipes armed; plus the documented limits:
        a third edge group dropped and counted, pad then keyboard with a held direction dropping the keyboard's attach, a mouse report at free 12 parked, a pad report at free 12 fed). MJ-13.2 gains the mutants R1-R8
        of the note's section 5.
    (6) MJ-16.3 INFORMATION: "(expected 0 ...)" gains "after kbd_input_init; the first status line of a boot may carry pt_defer > 0 and held pipes: information". The FAIL list is unchanged. MJ-16.4 gains FP35.
    (7) MJ-12.4: nothing changes in the identities; the reader never takes the first line of a segment as an endpoint of IP8.
    The one thing his text of the option does not state: the ten bytes protect against the floor and the repeat only (note section 3); the ratification question says so.

N-4 (2026-11-30, Gate 3, Sonnet 5.5; "Fixed, not worked around"; his answer "a: dentro R0574, ora (Recommended)", docs/gate3/risposte.md; nothing above is edited). R-USB-EPRESET-IDX: usbh_epreset_run (usb_enum.c, J_EPRESET)
    indexes the pipe with C.pref & 1u although USBH_PIPES is 4 (R0568's ADR-0090 A2 raised it from 2, ef6613bc, and left the mask; R0573's keyboard lines copied it; R0574's usbh_ptr_unmount and
    usbh_ptr_arm_ok repeat it). A halted interrupt IN on pipe 2 or 3 therefore reset, disarmed, unmounted and re-armed pipe 0 or 1 and was never recovered itself. The analysis, the test, the mutants and the
    self-check are in docs/gate3/n4_epreset_note.txt; the normative wording is:
    (1) usbh_epreset_run uses C.pref, not C.pref & 1u, at its six sites (the pipe pointer, usbh_kbd_unmount, usbh_ptr_unmount, usbh_kbd_arm_ok, usbh_ptr_arm_ok, usbh_pipe_arm), and begins with
        `if (C.pref >= USBH_PIPES) { usbh_job_end(); return; }`. Nothing else in the code changes (usbh_kbdled_run's `& 3u` and usb_boot.c's bit-field are not defects).
    (2) MJ-6.9 (a mouse or pad pipe disarmed while the device stays enumerated is unmounted) holds on every pipe 0..3; the unmount names the pipe that was disarmed. MJ-8.2 (the arm decision at the three arm
        sites) holds at the re-arm after an endpoint reset on every pipe.
    (3) MJ-13.1 gains T-EPRESET (tests/host/test_ptr_epreset.c, ctest r0574_epreset, in verify): errors on one endpoint of devices with HID interfaces on pipes 0..3 (the receiver's shape, a four-pipe shape,
        a keyboard and a mouse on pipes 2 and 3 in both orders), nreset 3 then disarmed 1 on the halted pipe and 0 on every other, the unmount of that pipe's mount only, the re-arm held when the ring is short,
        and the bound guard; MJ-13.2 gains the eleven mutants of docs/gate3/n4_epreset_note.txt section 6 (tests/host/mutate_epreset.sh).
    (4) The two S3b images are rebuilt (their sha256 change; docs/gate3/images_build.txt); the sitting, the run sheet's procedure and the reader do not change. The Gate 3 record's dated note 7 ("as R0573's
        code does") is superseded by this note.

N-5 (2026-11-30, Gate 4, Sonnet 5.5; "Fixed, not worked around"; his answers "a: correggo il lettore (Recommended)" (question 1) and "b: accetto senza" (question 2), docs/gate4/risposte.md, docs/gate4/domande.md; the questions
    were checked by a fresh session, docs/gate4/question_check_1.md; nothing above is edited but the dated pointers on IP7b, IP8, IP10b and HP8). The sitting S3b was run (logs r0574_s3b_f.log, r0574_s3b_p.log); the reader
    printed BOOT 1 PASS, BOOT 2 FAIL (IP8, 1,493 FAIL-ROWs). The defect is the reader's and this text's, not the mouse's:
    (1) THE DERIVATION OF IP8 WAS WRONG. IP8 (and IP7b, IP10b, "D in the lines' own clock") takes D = t(L2) - t(L1) and says "the true time between them is greater than D - 2 and less than D + 2". That assumed that the t=
        of a status line is real time. It is MACHINE (guest) time: guest.c prints next_status / CCK_HZ_PAL. The line's ratio= is (guest ms / real ms) x 100 over the window that ENDS at that line (d_cck = cck - mark_cck,
        d_t = now - mark_t, ratio = (d_cck * hz * 100 + den / 2) / den; mark_cck and mark_t are set at the start, at the previous status line and at a rewind). Machine time equals real time only at ratio=100. On the
        probe image (boot 2) ratio ranges 80 to 129, so 5 guest seconds are 3.9 to 6.25 real seconds (at ratio 129..80), while pt_floor (about 125 a real second) and pt_stat (once a real second) count real time: the growth of pt_floor per
        window, in real time, is 124.2 to 124.5 a second (the cumulative ratio of the counter to the guest's t= is 124.5 to 136.4, which is the symptom, not the rate). The floor was right and the reader's clock was wrong.
    (2) THE NEW RULE. The true interval between two lines L1 and L2 of one segment is the sum, over the lines k after L1 up to and including L2, of (t(k) - t(k-1)) * 100 / ratio(k). IP7b, IP8 and IP10b use it in place of D, with
        the same gates (2 s, 4 s), the same 125, 100, 2 and the same +-2 s of snapshot age; to the margin are added the rounding of the integer ratio (the true ratio is within +-0.5 of the printed one: at most 0.5 percent of
        a window at ratio 100, 0.6 percent at 80) and the overshoot of the status check past its threshold (below the line's max_step_cck), both summed per window and derived, not guessed (the comment in read_s3b.py).
        A pair whose span has a line with ratio 0 or no ratio= is NOT judged: the reader counts such pairs and prints the count as INFORMATION. The printed FAIL-ROW says both the guest D and the true interval.
    (3) DECLARED: THE RULE WAS CHANGED AFTER THE LOG WAS SEEN. His decision, question 1, "a: correggo il lettore (Recommended)": the same two logs are re-read, no extra boot. The corrected reader must still FAIL the
        faults proved on the PC (a floor frozen, a floor at 90 a real second, a repeat frozen) and PASS a log whose ratio varies 80..129 with the counters following real time (docs/gate3/s3b_injections.txt, the N-5
        injections of tests/target/inject_s3b.py; the old reader FAILs the varying-ratio log, shown in docs/gate4/n5_mutants.txt); the mutants are in docs/gate4/n5_mutants.txt. The blind review of N-5 (docs/gate4/blind_review_n5.md, finding 6) computed it apart: on every pair of lines the real logs give 0 FAIL also without the
        rounding margin, without the overshoot margin, with the previous line's ratio and with the PMU time (pmu cyc= / 1.5 GHz), so the PASS does not depend on anything added after the logs were seen. This text no longer
        says 'nothing was tuned': the repository cannot show it, and the 500/ratio rule had already been tried on these two logs by the question check (docs/gate4/question_check_1.md) before the code was written;
        the margins were derived from guest.c, and finding 6 is the evidence that they are not what makes the logs pass. The review's conditions are in docs/gate4/response_n5.md (the over-rate and edge injections,
        a step of t= other than 5 s inside a segment is NOT judged, the lower bounds round up).
        [ADDED 2026-11-30, repeat review condition 1 (docs/gate4/blind_review_n5b.md): the 'not judged' pairs were a way for a faulty log to read PASS (every 2nd status line missing and the floor frozen: 0 pairs judged, PASS). A status line missing inside a segment
        (a step of t= other than 5 s, STATUS-GAP) or a ratio of 0 / none on a line that is not the first of its segment (STATUS-RATIO; the first line after a reset is legitimate) is now a CAPTURE defect: that boot is INVALID, with the line label, in the family of the
        reader's other capture INVALIDs (late capture, and so on); the run sheet's verdict table already repeats an INVALID boot once. The pair-level guard and its INFORMATION counts stay (they say what was skipped), but a boot with any skipped span can no longer PASS. No new constant: the 5 s is the one the reader already had (PERIOD, guest.c:771).]
    (4) HP8 IS SPLIT. HP8 joystick: his a7 si and dm_orphan 0 (as before). HP8 mouse: CONFIRMED only if his a8 is si AND pt_unmount >= 1 in boot 1; NOT-REACHED otherwise (his a8 si with the mouse never unplugged in the log
        is NOT-REACHED: "the mouse was never unplugged in the log"; the reader before N-5 printed CONFIRMED there). His a8 no with a healthy log stays FAIL ANSWER-MOUSE-STACCO.
    (5) HIS a8 MAY BE "na". In the sitting his answer 8 was "N/A": the step was not done, the mouse was never unplugged (pt_unmount 0 throughout boot 1). His question 2, "b: accetto senza": no further boot. HP8 mouse is
        NOT-REACHED, recorded as the named risk R-USB-PTR-UNPLUG-BOARD (a mouse unplugged with a button held is proved on the PC only, for the converter part; on the board it is found by using the machine). It is never a
        FAIL and never an INVALID. The reader accepts "na" for a8 alone (--a8 na); any other answer must still be si or no.
    (6) The verdict table of docs/gate3/run_sheet_s3b.txt is not rewritten: a dated line points here. The two S3b images, the sitting and src/ do not change.
        [ADDED 2026-11-30, repeat review 2 (docs/gate4/blind_review_n5c.md, finding 3): the capture INVALID of the previous paragraph (STATUS-GAP, STATUS-RATIO) YIELDS TO ANY FAIL, as BOOT-NOT-COMPLETED does: it is returned in the final verdict after the FAIL list, together with the reader's other INVALIDs. A missing line does not make a FATAL, a cumulative counter (kbd_seq_gaps, dm_orphan, USB dead) or the stack false; the pair rules stay protected by the per-pair guard. Injections: one missing line (t=50) plus each of FATAL, USB dead, stack 5000, kbd_seq_gaps, dm_orphan, and ratio=0 at t=50 plus dm_orphan, all FAIL with that cause; a floor frozen with a missing line or ratio=0 reads FAIL IP8 (pairs still judged). Finding 2: ratio=0 on the first line after each reset PASSES and is now a selftest case. Note 1 (a plausibility bound on ratio=) DECLINED: no loss of capture produces a ratio of 10000 on every line, so the bound would be a new constant against no fault.]
        [NAMED RISK R-S3B-READER-TORN, 2026-11-30 (review n5c finding 4; pre-existing, NOT fixed in N-5): torn snapshots are accepted by design (FORMAT_NOTES.txt:9) and never counted as skipped, so a stuck stats seqlock (usb_boot.c:1204) or dense torn snapshots can leave the pair rules with few or no judged pairs and the boot reads PASS. The reader as ratified at Gate 3 already had this. The two real logs contain 0 torn lines (grep -a -c "torn": 0 and 0), so this reading is not exposed. To be fixed in the next release that touches a sitting reader (count torn lines, INVALID or FAIL above a stated share).]
