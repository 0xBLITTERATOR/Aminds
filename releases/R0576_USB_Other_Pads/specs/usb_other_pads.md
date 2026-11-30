SPEC - R0576 *every standard USB HID joystick and gamepad on the Pi's own USB* (P5b of Native USB Input): Gate 1's technical specification
=========================================================================================================================================

Status: revision 1 DRAFT (2026-11-30), for the blind Gate 2 and then his ratification BEFORE ANY CODE (ADR-0034 A2.4; Manifest 6.3). Texts only: nothing was built, run or verified beyond one `sizeof` on the host (OP-6.6) and the
  host probe of Gate 0; nothing was run on the board and none will be by this session. THE RECEIVER'S SECTION IS OPEN: section 12 is marked [PENDING S3b] (R0574's sitting S3b writes the receiver's report descriptors tonight);
  the rule that decides it is already fixed (his D2 a) and the exact check to run on the log is written there. HP2 is read from the same log (section 17, [PENDING S3b]). No clause outside sections 12 and 17 waits for S3b.
DRAFTED AGAINST R0574's UNMERGED RATIFIED TEXTS, branch r0574-gate0 head 12d771b4 (specs/usb_mouse_joystick.md revision 3 plus dated notes N-1..N-4, "MJ-n.m"; docs/adr_0090_a4_draft.txt "A4.n"/"A4-N"; docs/adr_0093_a1_draft.txt "A1.n";
  code read at that head, "R0574 file:line") and R0573's (merged to main: ADR-0093 "D1".."D18", ADR-0090 A3 "K1".."K9"). R0574 is NOT frozen and NOT on main: by CONCURRENT_RELEASE_PROTOCOL rules 3 and 4 R0576's Gate 3 is cut from main only after
  R0574's freeze-merge; if R0574's S3b or Gate 5 changes a clause cited here, this text is re-read against the change first (a "re-base note" in R0576's Gate 3 record). Integration order R0574 -> R0576.
Model in force: Sonnet 5.5 (claude-sonnet-5-5), the Gate 0 decision (R0576 Release Document "Model"; docs/gate0_research.md 9). No subagent ran. No deviation. NEW ARCHITECTURE: see section 21 (the coordinator decides Gate 2's reviewer).
Authority (Manifest 11.1): the Manifest, then the Release Document, then this specification. Where a ratified text and this file disagree the ratified text wins. This file proposes amendments (docs/adr_0090_a5_draft.txt, docs/adr_0093_a2_draft.txt);
  they bind only once ratified.
His decisions that bind it (docs/gate0/risposte.md, verbatim there):
  D1 "b: non ho altri pad adesso: basta provare con le carte d'identita' registrate" - the release is tested on the PC with standard HID example descriptors and the logged ones; on the board only the Competition Pro. "Tutti i joystick standard" stays
        NOT PROVEN on real pads; closing the milestone that way is his decision, at its closure (OP-17, R-USB-PAD-REAL).
  D2 "a: joystick e gamepad HID, senza Xbox/XInput (Recommended)" - Generic Desktop Usage 0x04 (Joystick) and 0x05 (Gamepad) application collections, with a hat or an X/Y pair and at least two buttons; XInput out; whatever declares itself mouse,
        keyboard or consumer control out.
  D3 "a: un giocatore ora, due giocatori in una release dopo (Recommended)" (after his question, answered by the coordinator) - every standard joystick drives the Amiga's SECOND port, several OR-summed; the mouse stays on the first port;
        two players are the register row R-USB-TWOPLAYER (new architecture: the packet contract carries one switch word), not R0576.
  D4 "a: come oggi, i primi due pulsanti (Recommended)" - the first button the pad declares is the fire, the second is the Amiga's second button; the others do nothing.
  and, from before: his words of 2026-11-26 "vorrei che alla fine funzionino tutti i joystick usb standard" (the milestone's row R-USB-OTHERPAD, NATIVE_USB_INPUT_MILESTONE_STATE.md:87); R0574's D1 a (the Competition Pro is never asked for its descriptor),
  E1 a (only the Competition Pro in R0574, "gli altri joystick arrivano in una release prima della fine della milestone"); "dobbiamo ridurre al minimo e all'essenziale i run sulla board"; his rule of 2026-11-25 (every foreseen failure of a sitting
  injected on the PC and shown distinguishable before an image is delivered); ADR-0034 A2.3 (the units: one copy, built by both producers; the RP2040 is not reflashed).
Round 2 (docs/gate1/domande.md, two questions): Domanda 5, the analogue threshold; Domanda 6, whether the Report ID / Push-Pop / collection fixes are made by editing the shared units or by a Pi-side wrapper. The text is written under the
  RECOMMENDED answer of each and marks the places where the other would change it (OP-8, OP-5.6). Neither answer is assumed in a way the text cannot be re-cut for.

Citation forms. "G0 n.m" = docs/gate0_research.md. "MJ-n.m", "A4.n", "A1.n" = R0574's texts above; "KB-n.m", "K1".."K9", "X1".."X3", "A3.n" = R0573's ratified ones. "ADR-0090 Dn", "U1".."U12" = docs/adr/0090-*.md on main; "ADR-0034 A2.n" = docs/adr/0034-*.md.
  HID = HID 1.11 (text layer /home/francesco/aminds-build/ref-notes-usb/spectxt/hid1_11.pdf.txt; "p." = the text layer's PAGE marker, "l." its line); HUT = HID Usage Tables 1.7 (hut1_7.pdf.txt, same folder). Code lines are at main 7b1616e4 unless
  "R0574". Grades: [PRIMARY] a source ADR-0088 S1 makes primary; [REPO] this repository; [R0574] that branch; [OBS] a board or PC observation on record; [PROBE] Gate 0's host probe; [INF] an inference of this text; [CONV] a convention with its reason
  (Manifest 7.2); [INHERITED] a convention the units already carry, named so that nobody reads it as sourced; [PENDING S3b] waits for R0574's log. A statement without a grade restates a ratified text or his answer. No line of Circle, Linux or
  U-Boot is consulted. WinUAE and vAmiga were not consulted: nothing the guest sees changes (OP-1.4).

Contents
  1  Scope, and what changes on the Amiga side (nothing)
  2  Files and declared regions
  3  The build option, its refusals, identity of the default images
  4  The two layers of the classifier
  5  The unit am_hid_select: the selection and the projection; the shared walk stays unedited (wrapper, not edit)
  6  Where it runs: core 3, a scratch map, the pad pool
  7  Several pads: mount, report, OR, deferral, unmount; the buttons
  8  The analogue threshold
  9  The wire and the ring room
  10 Bounds: stack, time, state, core 0, rule L
  11 Log records, counters, identities
  12 THE RECEIVER 3151:4011 [PENDING S3b]
  13 What changes in R0574's text (amendments)
  14 The K range (summary of ADR-0090 A5)
  15 The host tests, the mutants
  16 Acceptance AT-1..AT-9
  17 The hypotheses HP1-HP9 (HP2 [PENDING S3b])
  18 The sitting and its expected outcomes
  19 The register
  20 Gate 3's order of work and the readings it owes
  21 New architecture, open points


1. SCOPE, AND WHAT CHANGES ON THE AMIGA SIDE (NOTHING)
------------------------------------------------------

OP-1.1  R0576 makes the Pi's core-3 worker drive EVERY class 3/0/0 HID interface whose report descriptor declares a top-level Application collection of Generic Desktop Joystick (0x04) or Gamepad (0x05) and has the structure the Pico's
        rule already requires (a hat or an X/Y pair, and at least two buttons), by reading the descriptor ON CORE 3 into a SCRATCH map and then a per-interface map. The decoded switch word of every driven pad is OR-summed into the one SW_STATE word
        the wire already carries, to the Amiga's second port. The Competition Pro keeps its named path (never asked, stored descriptor, the map from core 0: MJ-7.2, MJ-10.1). [his D2 a, D3 a; MJ-7, A4.1]
OP-1.2  Out of scope: XInput and every non-HID pad (his D2 a); a second port or two players (R-USB-TWOPLAYER; the packet contract is untouched); the RP2040 firmware (never reflashed; ADR-0034 A2.3); the mouse path; the keyboard; the machine, the
        chipset, the pointing model, the F12 menu; pads whose cross is four buttons or the D-pad usages 0x90-0x93 (OP-4.3); Multi-axis Controller 0x08 (HUT Table 4.1) and every other application collection; a descriptor longer than the bound of OP-10.3.
OP-1.3  Nothing is edited in: src/machine/, include/aminds/, reference/, the Oracle, the Frozen Reference, src/hal/am_input_bridge.c, the packet frame and codes, kbd_input.c, the ten existing units of src/hal/usbhid/ (am_hid_descriptor,
        am_pad_report, am_pad_quirk, am_mouse_report, am_hid_report, am_hid_mount, am_kbd_state, am_keymap, am_hostmap, am_packetizer), the firmware. ONE NEW UNIT is added (am_hid_select, OP-5), which no firmware build lists. [OP-5.6 is the
        decision this rests on, his Domanda 6; under its option b the first two units named would be edited and the paragraph changes]
OP-1.4  WHAT IS SHOWN, NOT HOPED, ABOUT THE AMIGA SIDE: every SW_STATE frame a driven pad produces is the frame the Pico would produce for the same report [REPO am_pad_report.c:122-206: the one decoder], carried on R0573's wire; the model reads it
        as it reads the Competition Pro's (am_pointing_model.c:302, "m->sw = ev.arg & 0x3F"); the second port, the bits and the pins are R0471/R0472's and unchanged [REPO am_pointing_model.c:151-170, 227-245]. A combined word is a word like
        any other (the model holds ONE absolute switch state; "The switch port's state is ABSOLUTE", am_pointing_model.c:143-148). [REPO]
OP-1.5  The guest receives from core 3 the same packets the RP2040 would send for the same pad, with these named differences (OP-13.2): the Pi refuses a descriptor whose top-level collection is not a joystick or gamepad (the Pico accepts a mouse
        descriptor: [PROBE] walk_probe_output.txt line 1, ok=1); the Pi checks the Report ID and reads a multi-report descriptor correctly (the Pico mixes fields: [PROBE] line 3); several pads are OR-summed (the Pico keeps one map, g_pad_map:
        firmware/rp2040/src/main.c:65, :347, and a second pad overwrites it). Every other behaviour is the Pico's by construction: the SAME walk and the SAME decoder run on the SAME bytes whenever the descriptor needs no repair (OP-5.5's identity). [REPO; PROBE]


2. FILES AND DECLARED REGIONS (rule 3)
--------------------------------------

New:
  src/hal/usbhid/am_hid_select.c, am_hid_select.h   the selection and the projection (section 5): a pure unit, freestanding, includes only <stdint.h>, <stdbool.h> and "am_hid_descriptor.h" (for AM_HID_USAGE_QUEUE and the RI constants); linked
                                                     ONLY by the Pi image under AMINDS_USB_PAD. The firmware's CMakeLists names it nowhere (firmware/rp2040/CMakeLists.txt:6-7, :27-38 list the units by name [REPO]).
  tests/                                             R0576's own: releases/R0576_USB_Other_Pads/tests/host/ and tests/target/ (OP-15).
Edited, every added line under #ifdef AM_CORES_USB_PAD (C) or inside if(AMINDS_USB_PAD) (CMake), no line removed and none changed (the #else text is R0574's unchanged):
  src/hal/rpi4/usb_ptr.c      the pad glue grows (sections 6-9): a ninth entry point usbh_ptr_pad_walk, the pad pool, the per-pad state, the combined word, the deferral flag; usbh_ptr_mount/unmount/report/hold_poll/dead gain pad branches.
  src/hal/rpi4/usb_enum.c     ONE call after the descriptor dump at E15's completion (R0574 usb_enum.c:1475, "usbh_rdesc_dump"), measured with usbh_hw_now() around it; usbh_ptr_classify (R0574 :1096) gains the second source of pk = 2;
                              the removal path frees a pad slot of a pipe that never mounted; the log record PADCLS (OP-11).
  src/hal/rpi4/usb_host.h     the pipe record's pad-slot field pm (uint8: 0 none, n = slot + 1); the declaration of the ninth entry point; the state's buffers (OP-6.3).
  src/hal/rpi4/usb_cells.h    stat words px[16] APPENDED after pt[29] (OP-11.2); the sizeof assertion of the block conditional on the macro; the note subject, record type and enum values APPENDED (OP-11.1). NO new wire cell.
  src/hal/rpi4/usb_worker.c   the glue's state in usbh_state (OP-6.3).
  src/hal/rpi4/usb_boot.c, usb_boot.h   core 0: the status field's " px:" token; the PADCLS record's printer. Boot-time and status-time code only (OP-10.5).
  src/hal/rpi4/CMakeLists.txt the option AMINDS_USB_PAD, the refusal R0576-1, the sources and flags (OP-3), the banner token.
  CMakeLists.txt (root)       R0576's test block appended after R0574's; the verify DEPENDS line.
  tests/check_usb_worker.sh, tests/usb_worker_scan.py   the K lists (ADR-0090 A5), with their --selftest mutants.
  releases/R0566_USB_Sources_And_Move/tests/host/check_usbhid_move.sh   row M6 amended by name again (OP-3.7); releases/R0568_USB_Enumeration/tests/host/check_usbh_refusals.sh the row R0576-1.
  docs/adr/0090 (A5), docs/adr/0093 (A2), docs/adr/0034 (A2.4 annotations), NATIVE_USB_INPUT_MILESTONE_STATE.md, CLAUDE.md item 1's table.
Not edited (T-ID proves it for the OFF images): src/machine/, include/aminds/, reference/, src/hal/am_input_bridge.c, src/hal/usbhid/ (the ten existing units), the firmware.
Shared with R0574 (so R0576 is NOT disjoint: it is sequenced after, G0 5.1): usb_ptr.c, usb_enum.c, usb_host.h, usb_cells.h, usb_worker.c, usb_boot.c, the CMakeLists, check_usb_worker.sh, usb_worker_scan.py, check_usbhid_move.sh, the status line, the spec
  and ADR texts named in section 13. Gate 3 re-reads every cited line at its base and records each shift (OP-20.1).


3. THE BUILD OPTION, ITS REFUSALS, IDENTITY OF THE DEFAULT IMAGES
----------------------------------------------------------------

OP-3.1  AMINDS_USB_PAD (CMake option, default OFF) defines AM_CORES_USB_PAD=1 (the macro begins AM_CORES so that tests/r0542_frozen_view.py resolves it OFF in the files it views: R0573 KB-3.1's reason, MJ-3.1). [CONV]
OP-3.2  R0576-1 (FATAL_ERROR, in the file's form, naming the fix): AMINDS_USB_PAD=ON without AMINDS_USB_PTR=ON is refused (the pad glue is usb_ptr.c's; PTR needs KBD, KBD needs HOST: R0574-1, R0573-1). [CONV]
OP-3.3  A SEPARATE OPTION, not an extension of AMINDS_USB_PTR, so that R0574's candidate image (F + HOST + KBD + PTR) stays reproducible byte for byte after R0576 merges and R0574's S3b images stay the evidence of R0574 (T-ID, OP-3.5). [CONV]
OP-3.4  The banner token " usb-pad=on" follows " usb-ptr=on" and precedes " disk=" (MJ-3.5's slot); `message(STATUS "R0576 usb pad: ON")` is the build scripts' witness. [CONV]
OP-3.5  IDENTITY (U8, "Default images byte-identical until P6"; ADR-0034 A2.2 (1)). With AMINDS_USB_PAD=OFF every image is byte-identical to the same image built from the base B (main after R0574's merge): F, H, the bootstrap default, R0567's probe,
        the core-0 probe, the USB-host image, R0573's keyboard image AND R0574's candidates (PTR on, PAD off), kernel8.img and the ELF, cmp, by R0566's differential method as MJ-3.6 applied it; no ELF without the option holds a symbol of the pad
        selection (usbh_ptr_pad_walk, am_hid_select_, the pool, the px words, usb_cells' px member) (T-ID). With the option ON the images that change are exactly: F + HOST + KBD + PTR + PAD and the same with AMINDS_CORE0_PROBE. [T-ID]
OP-3.6  Sources and flags under if(AMINDS_USB_PAD): ../usbhid/am_hid_select.c and ../usbhid/am_hid_descriptor.c take the worker's compile options (-fno-lto, -mno-outline-atomics, -fno-jump-tables, -fno-tree-switch-conversion,
        -fno-tree-loop-distribute-patterns, -fno-optimize-sibling-calls: R0573 KB-3.10's list) because THE WALK JOINS THE K RANGE (OP-14); core 0's one boot-time call of the walk on the stored descriptor (MJ-10.1) then runs the same object, compiled
        with those flags, which changes no behaviour (a flag, not an edit; the walk is a pure function: T-PTT re-run on the candidate shows its map unchanged). am_pad_quirk.c stays core 0's (K4's reason, MJ-5.6, unchanged). [CONV; MJ-3.8 amended]
OP-3.7  R0566's row M6 ("no Pi image links a unit", check_usbhid_move.sh) is amended by name: with AMINDS_USB_PAD the image links the units of R0574's list and am_hid_select.c; without it M6 holds as R0574 left it. [REPO MJ-11.6]


4. THE TWO LAYERS OF THE CLASSIFIER
-----------------------------------

OP-4.1  LAYER 1 - IS IT A JOYSTICK (his D2 a). The interface's report descriptor is searched for its TOP-LEVEL APPLICATION collections (a Collection item with value 0x01 at nesting depth 0). The FIRST whose Usage Page is Generic Desktop (0x01)
        and whose Usage is Joystick (0x04) or Game Pad (0x05) is the SELECTED collection. If there is none, the verdict is NOTJOY and nothing is driven: a Mouse (0x02), Keyboard (0x06), Keypad (0x07), a Consumer page (0x0C) collection, a vendor
        page (0xFF00..) and Multi-axis Controller (0x08) are all "not a joystick" whatever their fields. Later joystick or gamepad collections of the same descriptor are COUNTED (px_extra) and not driven (OP-4.5).
        Sources: [PRIMARY HUT 3.5.3, PDF p.29 (G0 3.1): "Typical system software will search for application collections tagged with either a Joystick or a Game Pad Usage"; a mouse is searched as a Mouse application collection]; Table 4.1 gives
        Joystick 0x04 and Gamepad 0x05 as Application Collections (CA), Multi-axis Controller 0x08 (CA) (p.37, l.1156-1160) [G0 3.1]; HID: every top-level collection "must be an application collection" and "reports may not span more than one top
        level collection" (p.67, l.2884) [G0 3.2]. The collection's usage is the Local Usage item (and the Usage Page in force, or the page of an extended usage, HID l.2109-2113) declared before its Collection item: OP-5.2.
OP-4.2  LAYER 2 - CAN THE AMIGA'S SIX SWITCHES BE DRIVEN FROM IT. The Pico's structural rule, unchanged and unedited: am_hid_descriptor_walk's `ok` = (a hat, or an X axis and a Y axis) and a first and a second Button-page field
        [REPO src/hal/usbhid/am_hid_descriptor.c:281-285; am_hid_descriptor.h:119-120], run by the SHARED, UNEDITED walk on the projection of OP-5 (so that it sees one collection and one report). A selected collection for which no projection
        passes L2 has the verdict STRUCT. The mapping that follows is the project's and unchanged: the hat 0 = up and clockwise (INHERITED, R-USB-HATORIGIN), diagonals close both switches, X and Y as two switches each (section 8), low Y = forward,
        fire = the first Button field, second button = the second, any non-zero value counts [REPO am_pad_report.c:58-71, 104-120, 151-203; G0 1.2].
OP-4.3  WHAT L2 DOES NOT WIDEN (declared, registered R-USB-PAD-DPAD): a pad whose cross is four Button bits or the four D-pad usages 0x90-0x93, in no hat and no axis, is refused (STRUCT) as the Pico refuses it today (HUT p.48, l.1639-1642 allows it;
        G0 3.3 (L2)). Reason: no pad of his needs it (D1 b), a sound mapping needs a pad to read it from, and a widening of the structural rule is a change of C-PAD1 (his). Not a question now.
OP-4.4  The classifier acts ONLY on interfaces of class 3, subclass 0, protocol 0 (cls == {3,0,0}) of a device that is not the named one (the named device keeps MJ-7.2's path, unchanged). A pad that advertises a boot subclass is classified by R0573/R0574
        as a keyboard or a mouse before any descriptor is read (R0574 usb_enum.c:1077-1085) and is out (G0 3.7). [REPO]
OP-4.5  ONE COLLECTION PER INTERFACE: a descriptor with two joystick collections (a two-port adapter presents two) drives the FIRST; the others are counted (px_extra) and logged (the PADCLS record's `extra`). Reason: the pipe-to-map relation stays 1:1, and
        two players are R-USB-TWOPLAYER (his D3 a). Registered R-USB-PAD-MULTICOLL. [CONV]
OP-4.6  THE VERDICTS (one per walked interface, exhaustive, appended to the log's vocabulary, OP-11.1): DRIVEN (0); NOTJOY (1: layer 1 found no selected collection); STRUCT (2: layer 2 failed for every candidate Report ID); LONG (3: the descriptor, or its
        projection, exceeds the bound of OP-10.3, or the request returned more than the buffer); MALFORMED (4: a truncated item, a long item, an unbalanced Collection, a Pop with an empty stack, Report ID 0, or an Input item before the first Report ID in a
        descriptor that uses Report IDs); PUSHDEEP (5: more than 4 nested Pushes); EXTUSAGE (6: an extended (4-byte) Usage inside the selected collection); USAGEQ (7: more than 16 Usage items before one Main item in it); FIELDFAR (8: a field of the map
        ends beyond bit 512, which the 64-byte report copy cannot read); POOLFULL (9: the 8 pad slots are taken); TOORID (10: more than 4 distinct Report IDs with Input items in the selected collection). Only DRIVEN drives. [CONV; each refusal is VISIBLE: the
        alternative of a silent misread is the defect the Pico has]


5. THE UNIT am_hid_select: THE SELECTION AND THE PROJECTION; THE SHARED WALK STAYS UNEDITED
-------------------------------------------------------------------------------------------

THE FOUR DEFECTS OF THE SHARED WALK FOUND AT GATE 0 AND ONE FOUND NOW, each a fact about the unit (not about any device), and what the wrapper does about each. [REPO src/hal/usbhid/am_hid_descriptor.c]
  W1  it never looks at the collection (the AM_RI_MAIN_COLLECTION case does nothing but clear locals: :259-271): a Mouse descriptor in report-protocol form is ACCEPTED as a pad [PROBE walk_probe_output.txt line 1, ok=1 x=1 y=1 b0 b1].
      -> layer 1 (OP-4.1), a pre-pass the walk cannot do.
  W2  it keeps ONE report_id, the LAST it sees (:222-233), and takes the first hat/X/Y/buttons wherever they are: a descriptor with a button report under ID 1 and a hat report under ID 2 yields fields of two reports under ID 2 [PROBE line 3: rid=2,
      hat=1, buttons from report 1's offsets]; and am_pad_report_to_sw skips the first byte of every report if report_id != 0 without CHECKING it equals the report's own ID (am_pad_report.c:140-149), so a report of another ID on the same pipe is
      decoded as the pad's. -> the projection selects ONE Report ID (a candidate), and the glue checks the ID byte before the decoder (OP-7.3).
  W3  Push and Pop are ignored (the global switch's default, :234-235): after a Pop the globals the descriptor restored are not restored [HID p.26, l.678-684; D.1 uses them, p.74-75 (G0 3.2)]; D.1's fields of interest precede its Pop, so it passes
      [PROBE line 2: hat at bit 16, buttons 20 and 21], but a descriptor whose fields FOLLOW a Pop is misread. -> the projection expands Push/Pop into explicit Global items.
  W4  Report ID is reset at EVERY Report ID item (:230-231): "The same Report ID value can be encountered more than once in a report descriptor. Subsequently declared Input ... items will be found in the respective ID/Type report" [HID p.49, l.1994-1996],
      so the second run of an ID restarts the bit cursor and its fields land at the wrong offsets. -> the projection emits ONE Report ID item.
  W5  (found at this Gate 1) a LONG ITEM (prefix 0xFE: bSize 2, bType 3, tag 15; data length in the next byte, then a long-item tag, then data: HID 6.2.2.3, p.37, l.1193-1210) is skipped as a 2-byte item (item_data_len: :16-19, the prefix parse :194-203), so
      the walk resumes in the middle of the long item's data. HID defines no long item tags ("reserved for future use"), none is expected. -> verdict MALFORMED (visible refusal), never a resumption in the middle.
  Also, as limits not defects, stated so that nobody reads more into the walk than it does: a 4-byte (extended) Usage is truncated to 16 bits and bound to the CURRENT Usage Page (:243; HID l.2109-2113 says an extended usage overrides the page) -> EXTUSAGE;
  the Usage queue holds 16 entries (AM_HID_USAGE_QUEUE, am_hid_descriptor.h:79; further Usage items are silently dropped, :242-245) -> USAGEQ.
OP-5.1  THE API (declared at Gate 1, written at Gate 3; no code here): `am_hid_sel_verdict_t am_hid_select(const uint8_t *desc, uint16_t len, uint8_t *proj, uint16_t proj_cap, am_hid_sel_t *info);` where am_hid_sel_t carries the selected
        collection's page and usage, the number of further joystick collections, the number of candidate Report IDs, the projection's length and (set by the glue) the verdict's detail. It returns the verdict of layer 1 and of the selection's own
        refusals (NOTJOY, LONG, MALFORMED, PUSHDEEP, EXTUSAGE, USAGEQ, TOORID) and, for DRIVEN-so-far, FILLS `proj` ONCE PER CANDIDATE through a second function `am_hid_select_project(desc, len, candidate_index, proj, proj_cap, &plen)` that the glue calls in a loop,
        running the unedited walk on each projection until one passes (OP-5.4). The unit calls no function of am_hid_descriptor.o; it is pure over its arguments, holds no static object, no table, no string, no function pointer. [CONV]
OP-5.2  PASS 1 (scan; one linear pass, O(len)): parse SHORT items only (size code 3 = 4 bytes: item_data_len's rule, am_hid_descriptor.c:16-19; a long item or a truncated item ends the pass with MALFORMED). It keeps the SHADOW GLOBALS
        {usage_page, logical_min, logical_max, report_size, report_count, report_id} (the only globals the walk reads) and a Push stack of at most 4 shadows (a fifth Push: PUSHDEEP; a Pop with an empty stack: MALFORMED); the Collection depth (an End
        Collection at depth 0, or a descriptor that ends at depth != 0: MALFORMED); the number of Usage items since the last Main (more than 16 inside the selected collection: USAGEQ); and the FIRST Local Usage since the last Main (page: the high 16 bits
        of a 4-byte usage if it is one, else the shadow's usage_page). At each Collection item with value 0x01 at depth 0 it records that usage; the first with page 0x01 and usage 0x04 or 0x05 fixes the selected collection's start (the Collection item) and
        end (its matching End Collection); later such collections only increment `extra`. Inside the selected collection it records, for each Input item, the shadow's report_id; the distinct non-zero values, in order of first appearance, are the
        CANDIDATES (more than 4: TOORID); Report ID 0 as an item value: MALFORMED (HID p.46, l.1821: "Report ID zero is reserved and should not be used"); an Input item in the collection with report_id 0 in a descriptor that has any Report ID
        item: MALFORMED (HID p.49, l.1992-1993: "a Report ID must be declared prior to the first Input"). No candidate with Input items: the single candidate "no Report ID" (0). Any 4-byte Usage, Usage Minimum or Usage Maximum inside the selected
        collection: EXTUSAGE. [PRIMARY HID; CONV]
OP-5.3  PASS 2 (projection of candidate c; one linear pass, O(len); output at most proj_cap bytes: more is LONG): the output is, in order: (1) the SNAPSHOT of the shadow globals in force at the selected collection's start, as explicit Global items
        (Usage Page, Logical Minimum, Logical Maximum, Report Size, Report Count; each in the smallest size code that holds its value, a negative logical value in the smallest signed form); (2) `Report ID c` once, if c != 0; (3) every item of the selected
        collection, in order, with these rewrites: Report ID items are DROPPED; Push is dropped and Pop is replaced by the snapshot of the restored shadow (the five Global items); every Input item whose shadow report_id != c is rewritten as a FEATURE item
        with the same data bytes (prefix 0xB0 | size code instead of 0x80 | size code: same length; the walk ignores Feature for the cursor and clears its locals as it does for any Main item, am_hid_descriptor.c:259-271), so that no foreign field moves the bit
        cursor or is taken; every other item verbatim. Nothing after the selected collection's End Collection is emitted. The walk, run on this output, therefore sees ONE application collection and ONE report, with its globals explicit. [CONV; the walk's
        behaviour read in full]
OP-5.4  THE SELECTION LOOP (in the glue, OP-6.2): for each candidate in order, project, run am_hid_descriptor_walk(proj, plen, &scratch) UNCHANGED; the first candidate for which it returns true is DRIVEN with that Report ID (the scratch map's report_id is that
        candidate by construction); if none passes the verdict is STRUCT. After a pass, one more check, by the glue: every field the map found ends at or before bit 512 (hat, X, Y, button[0], button[1]: bit_offset + bit_size; the report copy is 64 bytes,
        MJ-7.7 (b)); else FIELDFAR. [CONV]
OP-5.5  THE IDENTITY PROPERTY (the test that makes "the Pi is the Pico where the Pico is right" a fact, T-PROJ): for a descriptor with exactly one application collection, at most one Report ID, no Push, no Pop, and nothing outside that collection that
        the walk reads, the walk run on the PROJECTION returns the same map, field for field, as the walk run on the original [INF; tested over the corpus: the HID D.1 example, the Competition Pro's 123 bytes, the synthetic corpus, OP-15]. Where the
        descriptor needs repair (W2-W4) the maps differ and the projection's is the correct one by the HID text cited at W2-W4.
OP-5.6  THE DECISION: A Pi-SIDE WRAPPER, NOT AN EDIT OF THE SHARED UNITS (RECOMMENDED; his Domanda 6, the question put in docs/gate1/domande.md). The choice is his because the other option changes the Pico's units: am_hid_descriptor.c and am_pad_report.c are
        compiled into the RP2040 firmware (firmware/rp2040/CMakeLists.txt:37-38 [REPO]; main.c:347 and :404 call them) and ADR-0034 A2.3 (3) states the milestone's stance ("The move changes no behaviour ... the RP2040 image built from the moved units is byte-identical
        ... The RP2040 is not reflashed"; 0034:1117); R0574 held it ("none edited", MJ-1.3). Option (a), the wrapper: the Pico's units are untouched and T-ID shows the firmware's compiled units byte-identical; the Pi's behaviour is the shared walk's plus the
        selection; cost: the Pico keeps W1-W5 until its next reflash (it is not reflashed in this milestone; the receiver case is its live defect, G0 1.3), and the Pi and the Pico differ in the named cases of OP-1.5 (a divergence the one-copy rule of A2.3 was meant to prevent,
        bounded here to one NEW unit that the Pico may adopt later without any edit of the walk). Option (b), edit the walk and the decoder: one copy and the Pico fixed at its next reflash; cost: a change to a ratified clause (the units' versioning, A2.3), a change of the
        walk's output or signature (an output for the collection's usage: a new field of am_pad_map_t, the RP2040's struct too, or a new parameter of a function the firmware calls at main.c:347), the firmware's image no longer byte-identical to his flashed one (R-DM-FWHASH), a re-proof of R0472's decode on every descriptor, and the Pico's behaviour changing for a pad that works today.
        The text below is written for (a). Under (b) OP-5 becomes an edit list of am_hid_descriptor.c/h (collection tracking, Push/Pop, one Report ID, long items) and am_pad_report.c (the ID check), the new unit disappears, K1 names the edited walk, and T-ID gains
        the firmware row "changed". [CONV; his]

6. WHERE IT RUNS: CORE 3, A SCRATCH MAP, THE PAD POOL
----------------------------------------------------

OP-6.1  WHY CORE 3 (G0 6.1, R0574's D-B): the unknown pad's descriptor exists only on core 3, in the 2,048-byte control buffer at E15's completion (usb_host.h:50 USBH_BUF_CTL_LEN [REPO]; usb_enum.c E15, R0574 :1433-1480), and the next control request overwrites it; sending
        the bytes to core 0 would need a reverse mailbox and core-0 code outside the per-line loop (rule L) and is new mechanism: not proposed. [REPO; INF]
OP-6.2  THE PLACE AND THE ORDER. At E15's completion for an interface with cls == {3,0,0} of a device that is not the named one, AFTER the HID LEN record and after the RDESC dump (R0574 :1475, so the log has the bytes whatever follows) and BEFORE `C.ifi++`: the worker-range
        code reads usbh_hw_now(), calls the ninth entry point usbh_ptr_pad_walk(ws, ifi, len) and reads usbh_hw_now() again; the difference is logged (OP-11.1). usbh_ptr_pad_walk: (1) len > OP_DESC_MAX (1,024) or the request returned more than the buffer: verdict LONG;
        (2) copy the descriptor from the control buffer (usbh_buf8) into the state's source buffer (a bounded byte loop: K5); (3) layer 1 and the selection (am_hid_select); (4) for each candidate: project, then run am_hid_descriptor_walk on the projection into the SCRATCH
        MAP, a local am_pad_map_t on the worker's stack (48 bytes, OP-6.6); (5) on a pass: the FIELDFAR check; allocate a pad slot (OP-6.4; none free: POOLFULL); copy the scratch map into the slot by a bounded byte loop (MJ-4.6's rule); set the pipe record's pm = slot + 1;
        (6) one PADCLS record, one counter. No frame is sent to the guest at classification. Interfaces that are not driven keep pk = 0, are counted pd_other at E16 as R0574 counts them, and are armed, counted and dropped as P3 ships them (MJ-7.12's behaviour for them stays).
OP-6.3  THE LIVE MAP IS NEVER THE WALK'S TARGET (the Pico's defect, firmware/rp2040/src/main.c:347 [REPO]: `am_hid_descriptor_walk(desc, len, &g_pad_map)` resets the live map first, am_hid_descriptor.c:169-191, so a later NON-pad 3/0/0 interface walked while a pad is
        mounted turns the pad's map into a refused one and the pad goes silent: am_pad_report_to_sw returns 0 when !map->ok, am_pad_report.c:129). Here the walk's `out` is the scratch map ALWAYS; the pad slot is written only after a pass, whole, by a copy; a refused walk
        touches no slot. T-PADGLUE shows it (a driven pad mounted, then a receiver-like interface walked and refused: the pad's slot and decode unchanged; the mutant that walks into the slot is killed). [REPO; CONV]
OP-6.4  THE PAD POOL: 8 slots (AM_HID_MOUNT_SLOTS, am_hid_mount.h:32: the tracker's own bound; a ninth interface is refused by the tracker and not parsed [REPO am_hid_mount.c:49-71]), each: an am_pad_map_t (48 bytes), the pad's last switch word (uint8), a used flag. A slot is
        freed when its pipe is unmounted, disarmed, removed (including a pipe that was classified and never mounted: the removal path frees pm != 0 whatever pk) or at DEAD. The NAMED device (ptt) takes a slot at E16 from the template copied once at init (MJ-7.6, P.map), so
        the report path has ONE shape for every pad. [CONV]
OP-6.5  STORAGE (all in usbh_state, K4; sizes [INF], measured at Gate 3): the source buffer 1,024 bytes and the projection buffer 1,024 bytes (OP_DESC_MAX; reused across candidates and interfaces: the worker is single-threaded and the call runs to its end), the pool 8 x (48 + 2) = 400 bytes,
        the glue's words (combined word, last sent, dirty flag, pad count) about 8 bytes: about 2.5 KB; sizeof(usbh_state_t) % 128 == 0 stays (ADR-0090 D6.3; Gate 3 pads it). The control buffer is untouched. [CONV]
OP-6.6  sizeof(am_pad_map_t) = 48: compiled on the host by this Gate 1 (gcc, -I src/hal/usbhid; R0574's MJ-4.5 had 48 by hand count, G0 6.5 said "about 56": CORRECTED here). The ptt cell's map[64] holds it (MJ-4.2). Gate 3 reads the aarch64 value. [REPO; measured]


7. SEVERAL PADS: MOUNT, REPORT, OR, DEFERRAL, UNMOUNT; THE BUTTONS
------------------------------------------------------------------

OP-7.1  PK == 2 FOR EVERY DRIVEN PAD. At E16, before the pipes are armed, usbh_ptr_classify (R0574 usb_enum.c:1096) gives pk = 2 to a class 3/0/0 HID pipe that is (a) of the named device (R0574's rule, unchanged) or (b) has pm != 0 from E15. Every other 3/0/0 pipe: pk stays 0,
        pd_other++, as R0574. A device may have several driven pipes. [R0574 MJ-7.4 amended, OP-13]
OP-7.2  MOUNT (R0574 MJ-7.6 generalised). usbh_ptr_mount for a pk == 2 pipe: am_hid_mount_add(&pmnt, ws, pi) on the ONE pad tracker; if it returns true (the first pad interface): DEV_STATUS(AM_PKT_DEV_SWITCH | AM_PKT_DEV_ATTACHED = 0x03) is staged and published
        (MJ-8.4), the combined word and the last-sent word are 0; a later pad's add returns false and sends NOTHING (a second pad is not a second device for the guest: one switch device). If the tracker refuses (full: 8), the pipe is not mounted: pm freed, counted (px_cls_full). [REPO am_hid_mount.c; MJ-7.6]
OP-7.3  THE REPORT (R0574 MJ-7.7 generalised). For a completion CC_SUCCESS or CC_SHORT on a pk == 2 pipe, after the count, length and civac and before the re-arm: (a) len == 0: ignored (MJ-7.7 (a)); (b) the first min(len, 64) bytes are copied to a private array on the stack;
        (c) am_hid_mount_has(&pmnt, ws, pi) false: counted and dropped; (d) THE REPORT ID CHECK: if the slot's map has report_id != 0 and report[0] != report_id, the report belongs to another report of the same interface: px_rid++ and nothing else (no decode; the pad's state is
        unchanged); (e) pd_rep++; sw_i = am_pad_report_to_sw(&slot.map, copy, n) (the UNEDITED decoder; for a map with report_id != 0 it skips the ID byte itself, am_pad_report.c:140-149); the slot's last word = sw_i; (f) combined = the OR of the last words of every mounted pad
        (including this one); (g) the publication rule of OP-7.5. The arm decision (MJ-8.2) follows unchanged: a pad pipe needs 5 free bytes. [CONV; REPO]
OP-7.4  OR-SUMMED, NOT CHOSEN (his D3 a): the word the guest sees is the bitwise OR of the six-bit words of every mounted pad, so that "the guest sees one joystick, as one player". Opposite directions of two pads close both switches (left and right): the same state a single pad
        with a hat and axes already produces by OR (am_pad_report.c:151-192, "The result is ORed with the hat's") and the model holds four independent pins, left/right are not paired (am_pointing_model.c:151-170 [REPO]); no cancellation is invented (No Magic). [CONV]
OP-7.5  PUBLICATION AND DEFERRAL: THE PAD IS STATE, NOT EVENT. R0574's room test for a pad report discarded it un-fed "because the named device restates its state 8 ms later" (MJ-8.5 (b), MJ-7.7 (d): true for the Competition Pro only, 122 reports a second whether or not it
        moves, S2b #42, #65-#95 [OBS]); a GENERIC pad may report on a change only (HID 7.2.4: the recommended default idle rate is infinity for joysticks and mice, PDF p.63 [PRIMARY, MJ-6.2]), so a discarded report would leave a direction or a fire stuck or lost: the mouse's class of defect
        (MJ-8.5, Gate 2 attempt 1, C1). THEREFORE: the pad's decoded word is always stored (OP-7.3 (e)); if combined != last_sent: if free >= 5 (ldar of rd: usbh_kbd_free) ONE SW_STATE(combined) frame is staged and published (MJ-8.4), last_sent = combined, pd_chg += the published
        count (and px_or++ if combined != sw_i: the OR changed what this pad alone would have said); otherwise NOTHING is staged, no SEQ value is spent, the DIRTY flag is set (px_defer++ once per episode). usbh_ptr_hold_poll, on every step BEFORE it arms any pipe and after the mouse's parked report:
        if dirty and free >= 5, send combined (if still != last_sent), clear dirty, px_flush++. A publication whose result says `dropped != 0` (an edge group lost its room between the test and the publish: MJ-8.5's only drop path) sets dirty and last_sent = 0xFF (unknown) so the state is re-sent: the state is
        never lost with the group. The pad pipe stays armed under the existing arm test (need 5, unchanged): the dirty word costs no hold. No pad report is ever discarded for room: R0574's pd_lost stays in the word list (MJ-12.2 index 17) and is expected 0 under the option (the reader keeps its
        reading); the deferral is px_defer. [CONV; INF; amends MJ-7.7 (d), MJ-8.5 (b)]
OP-7.6  UNMOUNT (R0574 MJ-7.10 generalised): for a pk == 2 pipe, at the removal point of MJ-6.9: its slot's last word is cleared and the slot freed; if am_hid_mount_remove(&pmnt, ws, pi) returns true (the LAST pad): last_sent = 0, combined = 0, dirty = 0, DEV_STATUS(AM_PKT_DEV_SWITCH = 0x02) is staged and
        published and NO SW_STATE(0) is sent (the detach alone clears the model's switch state: am_pointing_model.c:323-326 [REPO]); otherwise (another pad remains) the combined word is recomputed and published under OP-7.5 (a held fire of the pad that went is released). A disarm and rule 1
        take the same path (MJ-6.9); DEAD unmounts every pad best effort (MJ-8.8). A pad group dropped at an unmount is a FAIL as R0574's edge groups (pd_drop). [CONV; REPO]
OP-7.7  THE BUTTONS (his D4 a): the first Button-page field of the selected report in descriptor order is fire (SW bit 4, CIA-A PA7 low for the second port); the second is the Amiga's second button (SW bit 5, pin 9, the pot line); every other button does nothing. This is the walk's rule
        (am_hid_descriptor.c:141-147, "buttons_found < 2") and the decoder's (am_pad_report.c:194-203), unedited [REPO; am_pointing_model.c:227-245, 185-212]. On the projection "first" means first INSIDE the selected collection and the selected report (a button of another report of the same
        descriptor is not counted). [REPO; his D4 a]
OP-7.8  THE ARM DECISION FOR THE NAMED AND THE GENERIC PAD ALIKE: need 5 (MJ-8.2); a refused arm is a hold (the shared held flag; pd_hold once per episode); usbh_ptr_hold_poll re-arms. UNCHANGED. A pad pipe is never armed without a mounted tracker entry (MJ-7.6). [REPO MJ-8.2]
OP-7.9  A DRIVEN INTERFACE THAT DELIVERS NOTHING is not a fault of the glue: pd_rep stays 0 for it and the reader reports it as INFORMATION (a pad that waits for a vendor request or a feature report cannot be driven by this path, G0 7.2: declared a limit, R-USB-PAD-SILENT).


8. THE ANALOGUE THRESHOLD
-------------------------

OP-8.1  AS TODAY (his Domanda 5 a is the Recommended answer; the text is written under it): "pushed" is the outer QUARTER of the full logical range at either end, `quarter = (max - min) / 4`, closed iff v <= min + quarter or v >= max - quarter; for 0..255 that is 0..63 and 192..255 (255/4 = 63), a
        deflection from the centre of about half of the half-travel [REPO am_pad_report.c:104-120; MJ-7.8]. The quarter is the project's convention C-PAD2, declared 2026-10-03 and his ("continua"); nothing in HID or HUT defines a dead zone (HUT p.37, l.1297-1303: drivers "linearize", applications interpret) [REPO am_pad_report.c:73-86; G0 3.6].
OP-8.2  WHAT THE OTHER ANSWERS WOULD COST (put to him in Domanda 5): the threshold is a constant INSIDE the shared unit am_pad_report.c (axis_to_switches); the decoder takes no parameter. A different fraction therefore needs either an edit of the shared unit (the Pico's decode changes too, and so does the Competition Pro's on
        paper: its axes report only 0, 128 and 255, so no value moves, S2b/R0472 [OBS]) or a Pi-only second copy of the axis rule (a divergence, and a second place for his convention). Neither is recommended without a pad that needs it, and under D1 b there is none on the board. [REPO; INF]
OP-8.3  A pad with several analogue sticks: the walk takes the FIRST X and the FIRST Y of the selected report; a worn pad resting off-centre by more than a quarter reads as a held direction, ORed with its hat (G0 3.6). Declared, unchanged, not a goal (R-USB-PAD-STICKS).


9. THE WIRE AND THE RING ROOM
-----------------------------

OP-9.1  NOTHING NEW ON THE WIRE: the same packet frame and codes, the same ring, packetizer, SEQ stream, stage and publisher (R0573 D3, D6, D7; R0574 A1.1). The pad's frames are DEV_STATUS 0x03 at the first mount, DEV_STATUS 0x02 at the last unmount, SW_STATE when the combined word changes; no floor, no repeat for a pad
        (R0574 MJ-7.14, A1-N4: unchanged; for a change-only pad the exposure "a state the guest's model lost to a SEQ gap is restored by the next change" is R-USB-PTR-DROP's, now also covered for dropped groups by OP-7.5's re-send of the STATE after a drop). A refused interface sends NOTHING, not even
        DEV_STATUS 0x06 (it would clear the real pad's switch state through the model: MJ-7.11, MJ-7.12); 0x06 stays the named device's refusal only. [R0574]
OP-9.2  ROOM: unchanged tests (MJ-8.5, MJ-8.6): a SW_STATE group is 5 bytes; the three arm needs (mouse 15, pad 5, keyboard 100) and the stage guard stand. The combined word costs no more than one frame per report.
OP-9.3  The frame rate: a driven generic pad reporting at its bInterval (1-10 ms) changes the combined word only on a change; the wire carries at most one frame per changed report; with the Competition Pro's 122 reports a second and a stick at rest, none (MJ-7.7 (f)). [OBS]


10. BOUNDS: STACK, TIME, STATE, CORE 0, RULE L
----------------------------------------------

OP-10.1 STACK (U12, ADR-0090 D4: the static chain at most 4,096 bytes, docs/adr/0090-native-usb-host-stack.md:1106): the new chain is worker (E15's completion) -> usbh_ptr_pad_walk -> am_hid_select / am_hid_select_project (leaf) and -> am_hid_descriptor_walk (leaf: its locals are the walk state, about 100 bytes with usage[16], and no call but
        its six static helpers), the scratch map (48 bytes) and the shadow stack (4 x 13 bytes) on the glue's frame: about 400 bytes [INF, to be measured by the checker]; the heaviest path stays the keyboard's (MJ-5.7); Gate 3 reads the frames (K8) and records the figure.
OP-10.2 TIME ON CORE 3: the selection runs ONCE PER ENUMERATION of a class 3/0/0 interface of a non-named device, never in a poll and never in a report path. Its work is bounded by construction: pass 1 once, pass 2 plus the walk once per candidate (at most 4, plus the no-ID case) over at most 1,024
        bytes: at most 9 linear passes over 1,024 bytes, about 9,200 item-byte visits; at an estimated 20 instructions a byte and one instruction a cycle at 1.5 GHz that is about 0.12 ms worst case [INF, an ESTIMATE, not a measurement]; the worker polls every ~76 us (S2b: ~13,184 times per Amiga second [OBS; R0574 G0 6.2]), so
        the worst call delays the next poll by about two intervals, once per enumeration; the endpoints' own intervals are 1 ms or more. The call's real cost is MEASURED on the board by the worker itself (usbh_hw_now() around the call, OP-6.2) and printed in the PADCLS record (`dt`, counter ticks); the criterion of AT-8 is dt <= 2,000 us [CONV: about 26 poll
        intervals, an order beyond the estimate], and Gate 3 reads the host-side instruction count of the worst corpus case. Nothing in the call allocates, loops on a device-supplied count, or waits.
OP-10.3 BOUNDS (each a constant with its reason, No Magic): OP_DESC_MAX 1,024 bytes (the descriptors on record are 49, 59, 123 and 177 bytes; the HID spec's own D.1 example is under 100; a longer descriptor is refused LONG, visibly, and the constant is raised by a later release with a measured need: R-USB-PAD-LONG); OP_PUSH_MAX 4 (the spec's
        examples use one; deeper is MALFORMED-like and visible); OP_RID_MAX 4 candidates; the usage queue 16 (the walk's); the pad pool and tracker 8 (am_hid_mount.h:32); the report copy 64 bytes (MJ-7.7 (b)); the field bound bit 512 (the copy). [CONV; REPO]
OP-10.4 NO PER-LINE CODE ON CORE 0 (rule L, Manifest 4.4): R0576 adds none. Core 0's drain is R0573's, unchanged (MJ-10.2); the frames core 0 drains are SW_STATE frames that change (a few a second at most) and DEV_STATUS at a plug/unplug, fewer than R0574's 125 PTR_BTN frames a second already in the baseline (HP6, MJ-8.9). The status token and the PADCLS printer are
        status-time code in usb_boot.c, as R0574's tokens.
OP-10.5 RULE L is read on core 0's own code on R0576's own image (R0574 MJ-11.2's method: check_cck_structure.sh --verify and the strict comparison against B's F ELF, expected SAME against R0574's candidate) and on the board (boot 1 of the sitting, Spooky Town, with the keyboard, the mouse and the Competition Pro attached): a CRITERION, lead_min_us >= -5,000 us in
        every window (R0558) [REPO; MJ-11.3]. R0576 owes this reading on its own image; the amenders owe it (G0 6.4).


11. LOG RECORDS, COUNTERS, IDENTITIES
-------------------------------------

OP-11.1 RECORDS, APPENDED to R0574's enums (existing values unchanged, so earlier captures stay readable): USBH_REC_PADCLS (after USBH_REC_RDESC). Payload: a = (interface number << 8) | verdict (OP-4.6); b = (page << 16) | usage of the selected collection, or the FIRST top-level collection's if none was selected, 0xFFFFFFFF if the descriptor has none;
        c = report_id | (candidates << 8) | (extra << 16); d = source length | (projection length << 16); e = dt (counter ticks, low 32 bits); f = the fields the winning map found as bits (1 hat, 2 X, 4 Y, 8 button 0, 16 button 1). The printer (core 0): `[USBH] padcls t=<ms> slot=<n> if=<i> verdict=<name> app=<page:usage in hex> rid=<c> cand=<n>
        extra=<n> len=<src>/<proj> dt=<ticks> f=<mask>`. The verdict names: driven, notjoy, struct, long, malformed, pushdeep, extusage, usageq, fieldfar, poolfull, torid. The RDESC records of R0574 (MJ-9.1) are unchanged and are the bytes the verdict is checked against on the PC. [CONV]
OP-11.2 stat.px[16] appended after pt[29] (uint32; 64 of the 92 bytes left of the 208 reserved, the member's size stays 384; offsets _Static_assert'ed), published through the same seqlock: 0 px_walk (selections run), 1 px_drv (DRIVEN), 2 px_notjoy, 3 px_struct, 4 px_refused_other (long + malformed + pushdeep + extusage + usageq + fieldfar + torid),
        5 px_full (poolfull + tracker full), 6 px_mount (pad pipes mounted, the named device's included), 7 px_unmount (pad pipes unmounted, the same), 8 px_rid (reports of another Report ID dropped), 9 px_or (publications where the OR changed the word), 10 px_defer (episodes with no room), 11 px_flush (flushes by hold_poll), 12 px_extra (further joystick collections), 13 px_dt_max (the largest dt, ticks),
        14 px_prj (selections where the projection differs from the descriptor: a repair applied), 15 reserved 0. Every counter that names frames counts PUBLISHED frames (MJ-8.4). [CONV]
OP-11.3 usb0_status_field prints, after R0574's " pd:" block and from the SAME snapshot (MJ-12.3's rule, no new live word): " px: walk=<px_walk> drv=<px_drv> notjoy=<px_notjoy> struct=<px_struct> other=<px_refused_other> full=<px_full> mnt=<px_mount>/<px_unmount> rid=<px_rid> or=<px_or> defer=<px_defer> flush=<px_flush> extra=<px_extra> dtmax=<px_dt_max> prj=<px_prj>".
OP-11.4 IDENTITIES (the reader's, in MJ-12.4's three kinds; R0574's IP1-IP10b unchanged except as noted): IPX1 (snapshot) px_walk == px_drv + px_notjoy + px_struct + px_refused_other + px_full (every walk has exactly one verdict; POOLFULL counted once in px_full); IPX2 (snapshot) 0 <= px_mount - px_unmount <= 8;
        IPX3 (snapshot) pd_chg <= pd_rep + px_flush + px_unmount (a SW_STATE needs a fed report, a flush or the recomputation at a non-last unmount; a mount publishes no SW_STATE: replaces IP7's first inequality under the option); IPX4 (snapshot) px_or <= pd_chg; IPX5 (snapshot) px_flush <= px_defer (a flush needs a deferral episode; that a deferral is never left standing is shown by T-PADGLUE and by the guest's state, not by a counter); IP1 gains no term (pd_chg is already in its sum). T-READER injects each. [CONV]
OP-11.5 THE READER'S ROWS (read_s3b.py, R0574's, extended in R0576's own tests/target/): FAIL: any verdict that differs from the host prediction for the same bytes (the PADCLS record against the RDESC bytes decoded on the PC: OP-12.2's check); px_walk != the number of non-named 3/0/0 interfaces the log shows; pd_unsup > 0; px_rid > 0 with only the Competition Pro and
        the predicted-not-driven interfaces present (a report of a foreign ID reached a pad pipe); dt above 2,000 us; IPX1-IPX5. INFORMATION: px_prj, px_or, px_defer, px_flush, px_dt_max, pd_rep of a driven generic interface (OP-7.9). [CONV]


12. THE RECEIVER 3151:4011 [PENDING S3b]
----------------------------------------

THIS SECTION IS OPEN. Nothing in it is invented: the receiver's two non-boot interfaces are on record by their LENGTHS only (if1: class 3/0/0, endpoint 0x82, mps 16, report descriptor 177 bytes, byte sum 0x0000271d; if2: class 3/0/0, endpoint 0x83, mps 8, 20 bytes, sum 0x000006ba; if0 is the boot keyboard,
3/1/1, 59 bytes, 0x00000db3) [OBS logs/r0573_s3a_f.log:186-188, #13-#15, identical in every enumeration: 59/0xdb3, 177/0x271d, 20/0x6ba; releases/R0568_USB_Enumeration/docs/gate4/s2b_record.md; G0 2.6]. If1 and if2 delivered 0 reports at S2b [OBS, G0 4.2]. WHAT THEY DESCRIBE IS NOT KNOWN: R0574's S3b writes
their bytes to logs/r0574_s3b_f.log as `[USBH] rdesc t=<ms> slot=<n> if=<i> off=<16k> len=<L> hex=<32 digits>` records, 16 bytes each, at most 16 per interface (R0574 MJ-9.1; usb_boot.c RDESC printer [R0574]); both fit (177 = 12 records, 20 = 2). Not guessed here: [EXT] "a wireless receiver commonly carries a pointer, consumer-control or vendor interface" is a
hypothesis and decides nothing (G0 4.2).
OP-12.1 THE RULE THAT ALREADY DECIDES IT (his D2 a; OP-4.1): each of the two interfaces is classified by its descriptor's top-level APPLICATION COLLECTION USAGE, nothing else. A Mouse (1:0x02), Keyboard (1:0x06), Keypad (1:0x07), a Consumer (0x0C) or a vendor-page collection: NOTJOY, never driven, never takes the pad's place, sends no frame. A Joystick or Gamepad
        collection with the Pico's structure: DRIVEN, a pad like any other (and then the receiver IS a joystick for the guest, which the reader reports as information and which is correct by his D2 a). A joystick collection without the structure: STRUCT. A descriptor the unit cannot read safely: the named refusal (malformed, long, extusage, usageq...). The rule is the same whatever the bytes say;
        the bytes decide only WHICH verdict the table below shows.
OP-12.2 THE EXACT CHECK TO RUN ON THE LOG WHEN IT ARRIVES (docs/gate1/rdesc_check.py, written and exercised at this Gate 1 on synthetic fixtures only, OP-15.4): `python3 -I releases/R0576_USB_Other_Pads/docs/gate1/rdesc_check.py /home/francesco/projects/Aminds/logs/r0574_s3b_f.log` (the log is root-owned: read-only, never committed). It (1) collects the `rdesc` records of
        every (slot, if), reassembles the bytes in `off` order and requires the byte count to equal `len=` and, where the log has the existing `hid ... if=<i> rdlen= rdsum=` record of the same enumeration, the byte sum to equal `rdsum` (a mismatch is a printer or a log fault, not a verdict); (2) requires if1 = 177 bytes / 0x271d and if2 = 20 bytes / 0x6ba (R0568/R0573's record; a different value means a different device or firmware and is reported);
        (3) decodes the top-level collections by the rule of OP-4.1 and prints, per interface: the top-level collection's Usage Page and Usage, the Report IDs, the verdict the unit WILL return (the rule of OP-5.2-5.4 reimplemented independently in the script, not the C unit) and the walk's L2 reading by the same short-item rules; (4) prints the predicted PADCLS record. Then: (5) the same bytes become TWO FIXTURES in
        R0576's own tests (T-RECV, OP-15.1), typed into the test from the log (never computed from the unit) with the expected verdict from step 3; (6) the receiver rows of OP-18.3 and the reader's check (OP-11.5) are fixed from the same prediction BEFORE the image is built. [PROCEDURE; the script's decode is cross-checked at Gate 3 against the C unit on the corpus]
        EXPECTED VERDICT TABLE, decided beforehand (every row is the rule's consequence; the log selects the row):
          | what the interface's top-level collection declares            | verdict          | guest sees        | the reader                                                     |
          | Mouse 1:02, Keyboard 1:06, Keypad 1:07, Consumer 0C:01, vendor | NOTJOY           | nothing           | PASS if the board's record equals this                         |
          | Joystick/Gamepad 1:04/1:05 with hat or X/Y and two buttons     | DRIVEN           | its pad's frames  | PASS if equal; INFORMATION "the receiver is a joystick"        |
          | Joystick/Gamepad without the structure                         | STRUCT           | nothing           | PASS if equal                                                  |
          | longer than 1,024, long item, extended usage, > 4 Push ...      | LONG/MALFORMED/..| nothing           | PASS if equal; INFORMATION naming the refusal (a finding)      |
          | no top-level Application collection at all                     | NOTJOY           | nothing           | PASS if equal; INFORMATION (malformed-but-readable)            |
          No inference is drawn from the lengths 177 and 20.
OP-12.3 WHAT THIS SECTION'S CLAUSES DEPEND ON, listed so that Gate 3 finds nothing hidden: (a) OP-18.3's two receiver rows; (b) T-RECV; (c) the reader's prediction rows; (d) whether if1/if2 reports were ever observed to change a pad word (they delivered 0 reports at S2b); (e) nothing else in this specification. If the S3b log is missing, truncated (a `rdesc` group without its `rdsum`) or from a failed boot, this section stays open and Gate 3 does
        NOT start T-RECV; the rest proceeds (the rule is fixed).
OP-12.4 THE TAKE-OVER GUARANTEE, independent of the bytes: a NON-DRIVEN interface is not mounted (pk 0), its reports are counted (xfer) and dropped, and the pad word is the OR of the MOUNTED pads' words only; with the Competition Pro as the only pad no receiver report can change SW_STATE. Under a DRIVEN receiver the OR makes it one more pad (OP-7.4): by his D2 a that is correct for a device that declares itself a joystick. [INF from OP-7; T-PADGLUE]


13. WHAT CHANGES IN R0574'S TEXT (amendments; R0574 is ratified and unmerged: the amendments are placed when R0576 is ratified, by dated notes in R0574's merged specification and ADR texts)
-----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------

OP-13.1 THE THREE THE COORDINATOR NAMED, AND R-USB-PTR-MULTI:
  MJ-7.4 (CLASSIFICATION: "pad pipe = the named device only; every other class 3/0/0 interface is NOT a pad pipe") -> a pad pipe is (a) the named device's interface (unchanged) or (b) an interface whose descriptor the selection DROVE (pm != 0); every other 3/0/0 interface stays as written (pk 0, pd_other++, armed, counted, dropped, no frame). [OP-7.1]
  MJ-7.9 (4) (DEVIATION FROM THE RP2040: "the pad is armed only for the NAMED device ... the RP2040 drives any pad whose descriptor the walk accepts; his question E1") -> the deviation CHANGES SIDE: the Pi now drives every classified pad; the named differences from the RP2040 are the three of OP-1.5 (layer 1; the Report ID and the projection; several pads OR-summed), and the pad is
        not armed for an interface that the selection refused. [OP-1.5]
  MJ-7.12 (OTHER JOYSTICKS: "NOT driven: no pad pipe, no map, no frame ... pd_other++; its descriptor is requested and its BYTES are written to the log") -> SUPERSEDED for interfaces that pass layers 1 and 2; STILL HOLDS, word for word, for every interface that does not (including the receiver's, if its descriptors say so): not driven, no frame (not even 0x06), armed, counted, dropped, descriptor bytes in the log.
        His E1 a price ("gli altri joystick arrivano in una release prima della fine della milestone") is PAID by this release, within D1 b's proof (tests on the PC, the board with the Competition Pro only). [OP-4, OP-6]
  R-USB-PTR-MULTI (R0574 spec:755-756, :786: "one mouse converter, one pad map and one switch state ... a second mouse or pad give spurious edges, not fixed") -> SPLIT: for PADS it is CLOSED by the per-pad slot and the OR (OP-6.4, OP-7); for MICE it STANDS (one mouse converter; a second mouse is unchanged and out of scope). The row is rewritten in section 19.
OP-13.2 ALSO AMENDED (found while writing; each with its reason):
  MJ-7.6 (the map "copied from ptt into usbh_state ONCE at usbh_ptr_init"; "a second pad interface's add returns false: no frame, and it is not decoded separately (one pad map, one state)") -> the ptt copy is a TEMPLATE for the named device's slot; every pad has its own slot and is decoded separately (OP-6.4, OP-7.2).
  MJ-7.7 (d) and MJ-8.5 (b) ("a pad report discarded un-fed (pd_lost): the named device restates its state 8 ms later" - true of the named device only; MJ-8.5 says so itself) -> the pad's word is stored and the publication deferred by the dirty flag (OP-7.5); pd_lost stays and is expected 0.
  MJ-7.7 (e) (the decode of a map with a Report ID) -> the glue checks the ID byte first (OP-7.3 (d)); for the named device report_id is 0 and nothing changes.
  MJ-7.10 (unmount: "NO SW_STATE(0) is sent") -> unchanged for the LAST pad; for a pad that leaves while another remains the combined word is recomputed and published (OP-7.6).
  MJ-4.8 (the glue's state), MJ-4.2/4.5 (ptt as the only map source) -> the pool and the buffers (OP-6.5); ptt remains the named device's source.
  MJ-3.8, MJ-5.2, MJ-5.6 ("am_hid_descriptor.o and am_pad_quirk.o are CORE 0's ... the walk is a loop with switch statements ... neither is needed on core 3") -> am_hid_descriptor.o JOINS the K range (and am_hid_select.o is in it); am_pad_quirk.o stays core 0's. A4.2's own closing paragraph names this case ("Had it been b: am_hid_descriptor.o would join the K range
        ... the K list stays a list change"); it is now taken (section 14).
  MJ-11.6 (M6's list), MJ-12.2 (stat words: px appended), MJ-12.3 (the status line), MJ-12.4 (IP7's first inequality under the option: IPX3), MJ-16.3 (the reader's rows: "pd_other" and "pd_map != 1" stay; the new rows of OP-11.5), MJ-1.2 (the out-of-scope list: "a joystick other than the Competition Pro" leaves it), MJ-20.2 (history of E1).
  A1.4 (ADR-0093: the pad carries neither timed duty) -> unchanged, restated with the re-send of state after a drop (ADR-0093 A2).
OP-13.3 NOT CHANGED: MJ-6 (the mouse path), MJ-7.1-7.3, 7.5, 7.8, 7.11, 7.13, 7.14, MJ-8.1-8.4, 8.6-8.10, MJ-9 (the dump: it stays for every 3/0/0 interface whose request completed and is what the verdicts are checked against), MJ-10, the K rules' meanings (list changes only, section 14), the named-device rule (A4.1), the Competition Pro's path end to end. [R0574]


14. THE K RANGE (SUMMARY OF ADR-0090 A5)
----------------------------------------

THE TEST THE TEXT APPLIES TO ITSELF (A4-ii's): the new objects are written out and each K rule is checked against them; a change of CONTRACT would be a new rule, a relaxed rule, a new exception, a third range or a K rule whose meaning changes. None is needed: LIST CHANGES ONLY. The units were READ in full for this test: am_hid_descriptor.c (286 lines): no static or
global object, no const table, no string, no function pointer, no call but its six static helpers (item_data_len, item_data, item_data_signed, clear_local, field_usage, take_input), switch statements on item type and tag (-fno-jump-tables keeps them compare chains), a zeroing loop by hand (:165-191, no memset), `usage[16]` and the state struct on the stack
[REPO]; am_hid_select.c: the same discipline by construction (OP-5.1). [INF; CONV]
  K1  targets gain the functions of am_hid_descriptor.o and am_hid_select.o; the closed list of six worker functions is unchanged (usb_ptr.o's new code uses usbh_buf8 and usbh_log, both already listed, and usbh_hw_now is called by usb_enum.c, not by the K range: the glue calls no clock); K1's explicit refusal of "a function of am_hid_descriptor.o" (A4.2) is REMOVED for the walk and kept
      for am_pad_quirk.o; the ninth entry point usbh_ptr_pad_walk is called from the worker's range at E15's completion (no new restriction on usbh_dead: the call does not call it).
  K2  the budgets: am_hid_descriptor_walk and am_hid_select hold NO indirect call; usb_ptr.o's literal total is unchanged.  K3  no new function address (the callback stays one).  K4  usb_ptr.o, am_hid_select.o and am_hid_descriptor.o define no .data, .bss or .rodata.  K5  the two new K objects carry A3's flag list.  K6, K7  extended unchanged.
  K8  the stack graph gains usbh_ptr_pad_walk -> {am_hid_select, am_hid_select_project, am_hid_descriptor_walk} (leaves); acyclic; the bound stays 4,096.  K9  one mutant per delta: MK1h (a call to am_pad_quirk_cpro from the new code: {K1}), MK2f (a blr in am_hid_select.o: {K2}), MK4c (a .rodata in am_hid_select.o: {K4}), MK4d (a static in am_hid_descriptor.o: {K4}),
      MK5c (a missing flag on either new object: {K5}), MK8f (an inflated frame in usbh_ptr_pad_walk: {K8}), MK8g (a cycle through the new node: {K8}); R0573's and R0574's mutants run unchanged.
  The entry points: SEVENTEEN (R0573's eight, R0574's eight, usbh_ptr_pad_walk); A3's sentence "ends at a direct call to any function named usbh_kbd_ or usbh_ptr_" is unchanged in its prefixes.


15. THE HOST TESTS, THE MUTANTS (R0576's own tests/, never appended to an older release's file: Francesco, 2026-09-22; each reuses R0568's and R0574's harnesses by INCLUDING them)
-----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------

OP-15.1 THE TESTS (each a COMMAND of verify and a DEPENDS entry; all host; none on the board):
  T-SEL      am_hid_select over the CORPUS (OP-15.3): every verdict of OP-4.6 on a descriptor that earns it, typed expected values; the boundaries: 1,023/1,024/1,025 bytes, Push depth 4/5, candidates 4/5, 16/17 Usage items, field ending at bit 511/512/513, a long item, a truncated item, an End Collection at depth 0, Report ID 0.
  T-PROJ     the projection and the unedited walk, one test per defect: W1 (a Mouse descriptor -> NOTJOY; the same bytes through the bare walk -> ok, the [PROBE] fact kept as the test's contrast), W2 (two Report IDs: the map's offsets are those of the selected report; a report of the other ID is dropped by the glue's check), W3 (a Pop BEFORE the fields of
             interest: the globals restored; D.1's example: the map equal to the bare walk's, the identity property OP-5.5), W4 (the same Report ID twice: one cursor), W5 (a long item -> MALFORMED); the IDENTITY PROPERTY over the corpus; the Feature rewrite (same length, the cursor unmoved).
  T-CPRO-EQ  the Competition Pro's 123 bytes (am_pad_quirk.c) through the SELECTION give a map byte-equal to the core-0 walk's (MJ-7.8's fields typed), so the generic path would drive the named pad identically; the decode of every MJ-7.8 vector through the pool slot equals the vector (the named device through the slot).
  T-PADREP-X am_pad_report_to_sw on maps from the corpus against hand-derived vectors (a hat 1..8 and a 0-based hat, signed and unsigned axes, a 16-bit axis, buttons at odd offsets); NONE computed from the unit.
  T-PADGLUE  the glue against R0568's fake xHCI EXTENDED (fake_dev_u.c): a pad of the corpus and the receiver-like interfaces (177 and 20 bytes, mps 16 and 8) enumerated; the PADCLS record and the verdict; E15's order (dump, then the call); the SCRATCH map (a refused walk after a mounted pad leaves the slot and the decode unchanged: OP-6.3; the mutant that walks into the slot is killed); the pool
             (8 mounted, the ninth refused POOLFULL, slots freed at unmount, disarm, rule 1, removal of a never-mounted pipe, DEAD); the tracker's attach/detach (first pad 0x03, second nothing, a non-last unmount recomputes, the last 0x02 with no SW_STATE(0)); OR-sum of two and three pads in every mount order and every unmount order, the model's switch word read through am_pointing_post;
             the Report ID check (a foreign-ID report counted px_rid and the state unchanged; an ID-less map); the DEFERRAL (the ring pre-filled to every free level 0..4: the word stored, no frame, dirty, flushed by hold_poll when room, the final guest state equal to the pad's; a release deferred is not stuck: the FP of OP-18.4); the re-send after a dropped group; the named device through the same slot path;
             K-range-style call-order checks; a driven interface that delivers nothing (OP-7.9).
  T-WIRE-PAD one pad on the pool path against the RP2040's order of calls (units into a packetizer into am_input_bridge_byte): identical events, counters and port records for the corpus's pads (the Pi equals the Pico where the Pico is right); several pads against the OR computed by the test.
  T-CELLS-PA the ring with three producers (R0574's T-CELLS-P) plus the pad's deferral and flush in every interleaving of whole entry points.
  T-RECV     [PENDING S3b] the receiver's two descriptors as typed from the log, with the verdicts of OP-12.2's step 3; absent until the log is read.
  T-READER   tests/target/read_s3b.py extended: every foreseen failure of OP-18.4 injected as one edit of a good log (the PADCLS rows, IPX1-IPX5, dt, the receiver prediction rows), the false-FAIL guards, R0574's reader cases re-run unchanged.
  T-ID       OP-3.5; T-K-ELF (check_usb_worker.sh with ADR-0090 A5's lists and its --selftest); T-K-NAMES (usb_ptr.o's, am_hid_select.o's and am_hid_descriptor.o's undefined symbols name nothing of the port, a model, the menu, the bridge, am_pad_quirk_); T-DRAIN, T-STRUCT (R0574's re-run on the candidate); T-PTT, T-WIRE-P, T-KBD-R,
             T-CELLS-R, T-PTR (R0574's, re-run on the PAD-ON candidate with their expectations unchanged except the amended clauses of OP-13, each amended assertion edited where it lives, by name).
OP-15.2 THE MUTANTS (each killed, a survivor argued; mutate_usbpad.sh in R0576's tests/): the walk targeting the slot instead of the scratch map; the layer-1 test removed; layer 1 accepting 0x02 or 0x06 or 0x08; the first collection taken instead of the first joystick one; the Report ID check removed; the check comparing the wrong byte; the candidates' order reversed; the Feature rewrite
        changed to a drop (the cursor moves); the Report ID item kept in the projection; Pop not expanded; Push not counted (no PUSHDEEP); a long item skipped as a short one; the 16-usage bound removed; the extended-usage refusal removed; the 1,024 bound off by one either way; the FIELDFAR bound 512 -> 513 or removed; the pool freed at the wrong place (a never-mounted pipe leaks a slot); a ninth
        pad mounted; the OR replaced by the last pad's word, by the first's, by AND; the dirty flag not set on no room, not cleared on flush, flushed before the room test; a deferred word sent without room (a SEQ gap); SW_STATE(0) sent at the last unmount; the combined word not recomputed at a non-last unmount; DEV_STATUS sent for the second pad's mount; DEV_STATUS 0x06 sent for a refused
        interface; the unsupported frame clearing the real pad (R0574's mutant, re-run); the dt measured around the wrong call; the PADCLS verdict code swapped; a counter on the wrong verdict; px_rid not counted. Plus the K9 mutants of section 14.
OP-15.3 THE CORPUS (every entry's source named; none rests on [EXT] alone; each fixture is TYPED bytes with its expected verdict, never computed from the unit): HID 1.11 Appendix B.1 (the boot keyboard), B.2 (the boot mouse, report-protocol form) and D.1 (the example joystick) from the pinned text layer (hid1_11.pdf.txt l.3195-3240 for D.1, [PROBE] bytes); the Competition Pro's 123 bytes
        (am_pad_quirk.c; decoded by hand at R0574's Gate 1, MJ-7.8); SYNTHETIC descriptors written for this release from HUT 3.5.3 and HID 6.2.2 (declared synthetic in the test's header): a gamepad with a hat and two buttons; an X/Y-only pad; a signed 16-bit X/Y pad; a hat 1..8 pad; a descriptor with two Report IDs (the probe's); the same ID twice; a Pop before the fields;
        a gamepad plus a Consumer collection; a Mouse plus a Joystick in one descriptor (mouse first); two Joystick collections; a keyboard-with-pointer; a Multi-axis Controller; a four-button D-pad pad (STRUCT); a vendor-page collection; each refusal's case; and the logged ones: 0738:2217's (NOT ON RECORD, absent) and the receiver's two ([PENDING S3b]). "Standard HID example descriptors" (his D1 b)
        are the first three and the synthetic set built from the standard's own rules; a real third-party pad's descriptor is NOT in the corpus unless it appears in a log (no pad of his exists, D1 b): R-USB-PAD-REAL.
OP-15.4 docs/gate1/rdesc_check.py (OP-12.2) was run at this Gate 1 ONLY on fixtures written from the Competition Pro's 123 bytes, the HID D.1 example and the HID B.2 mouse, formatted as `rdesc` records, to show it parses the log's grammar and reproduces the walk probe's facts; it proves nothing about the receiver. It lives in docs/, not in src/ or tests/; Gate 3 turns its decode into T-RECV's cross-check.


16. ACCEPTANCE (final at Gate 1)
--------------------------------

AT-1  ADR-0090 Amendment A5 and ADR-0093 Amendment A2 RATIFIED by him after a blind Gate 2 and before any code (ADR-0034 A2.4), with his answers to Domande 5 and 6 recorded; section 12 closed from the S3b log before Gate 3 begins T-RECV.
AT-2  With AMINDS_USB_PAD=OFF every image of OP-3.5 (R0574's candidates included) cmp-identical to B (kernel8.img and ELF); no default ELF holds a pad-selection symbol (T-ID); the firmware's compiled units byte-identical to B's (under Domanda 6 a; under b the firmware row is "changed", stated).
AT-3  Rule L on core 0: check_cck_structure.sh --verify and the strict comparison read and recorded; R0568's clause (c) as R0573 and R0574 amended it holding; boot 1's rule-L row is a criterion (OP-10.5).
AT-4  The option builds; R0576-1 fires; check_usb_worker.sh with U1-U12, K1-K9 as ADR-0090 A5 extends them and its --selftest, the den and flip scans, the drain checks, check_rpi4_boot_image.sh and check_usbhid_move.sh (M6 amended again) pass on the candidate's ELF; the stack chain <= 4,096 (K8).
AT-5  T-SEL, T-PROJ, T-CPRO-EQ, T-PADREP-X, T-PADGLUE, T-WIRE-PAD, T-CELLS-PA, T-RECV, T-READER, T-K-NAMES pass and R0574's T-PTT, T-WIRE-P, T-KBD-R, T-CELLS-R, T-PTR re-run on the candidate pass (amended assertions named); every foreseen failure of OP-18.4 is injected on the PC and shown distinguishable, or declared NOT SEPARABLE in advance.
AT-6  The mutants of OP-15.2 and section 14 killed (survivors argued); the frozen checks amended where they live.
AT-7  The full verify, VERIFY_EXIT=0, on a fresh clean clone of the code commit, alone under the timing lock (/home/francesco/aminds-build/.timing.lock).
AT-8  The sitting (his, one boot, OP-18), read by the extended reader: the Competition Pro as at R0574's S3b (the named path unchanged: rd=named at the first enumeration, no vid 0x0738, pd_map 1, the joystick moves and fires in the title); the receiver's two interfaces classified exactly as the host predicted from the log (OP-12.2); no frame to the guest from any non-driven interface; px_walk equal to
      the number of non-named 3/0/0 interfaces; dt <= 2,000 us; rule L held up to "menu opened" with the three devices attached (criterion); stk <= 4,096; every R0574 FAIL row that still applies. An INVALID boot is repeated once; a FAIL is the board's answer (a corrective release).
AT-9  Every HP of section 17 recorded CONFIRMED, REFUTED or NOT-REACHED; the milestone's R-USB-OTHERPAD closed ONLY as far as D1 b allows: "driven by the rule on the PC and on the Competition Pro on the board; real third-party pads not proven" (R-USB-PAD-REAL); the closure of the milestone with that gap is his decision at the closure.


17. THE HYPOTHESES (each with its signature, written BEFORE the sitting)
------------------------------------------------------------------------

HP1   [PENDING S3b] (this release's reading of R0574's HP2) the Competition Pro stays 0079:181C through a cold boot when never asked. R0574's S3b reads it (an hid record "rd=named", no dev record with vid 0x0738, no rdesc record for it: R0574 MJ-15 HP2). R0576's premise needs it: the Competition Pro is the one pad on the board and its path must be the named one. READ FROM r0574_s3b_f.log BEFORE Gate 3 starts: CONFIRMED -> nothing
      changes; REFUTED (any dev record vid=0x0738, FP21) -> R0576 is BLOCKED behind R-USB-CPRO-CAUSE (the board's only pad would not hold its identity) and returns to the coordinator. WHAT HP1 DOES NOT SAY about unknown pads: R0576 must ASK every unknown pad for its descriptor (there is no other source), which is exactly the action that changed one pad's identity at S2b (G0 7.3). The evidence for asking OTHER devices is the receiver: asked at every
      enumeration since S2b, never dropped (the hid LEN records of if1/if2, r0573_s3a_f.log:187-188) [OBS]; no pad of his exists to ask (D1 b). So "asking an unknown pad does not change its identity" is NOT PROVEN for pads; the late-drop rule recovers a pad that leaves (the next enumeration is without the request, so without a descriptor: unsupported) (A2.1 rule 2, MJ-7.12); registered R-USB-PAD-IDENT.
HP2   [PENDING S3b] the receiver's if1 and if2 verdicts equal the host prediction (OP-12.2): CONFIRMED when the two PADCLS records of the sitting equal the two predicted lines; REFUTED by any difference (a code defect: the PC and the board disagree on the same bytes).
HP3   the Competition Pro through the pool slot behaves as R0574's S3b read it: pd_rep > 0, pd_chg > 0, the joystick moves and fires (his answers), px_rid == 0, pd_lost == 0. REFUTED by a missing frame or a stuck direction.
HP4   the selection's cost on the board: dt <= 2,000 us for every interface (information below, criterion above): CONFIRMED by px_dt_max.
HP5   rule L holds with the three devices attached up to "menu opened" on R0576's image (as R0574's HP7): lead_min_us >= -5,000 in every window, throttled 0.
HP6   unplugging and replugging the Competition Pro on another socket frees and reallocates its slot, leaves nothing held in the guest (his answer; dm_orphan 0), and re-sends DEV_STATUS 0x03 then 0x02 as R0574's HP8.
HP7   replugging the receiver repeats the same two verdicts with px_walk growing by exactly two (the selection runs once per enumeration; no slot leaks).
HP8   (information) a driven interface that delivers nothing (OP-7.9) and a deferral episode (px_defer > 0) are expected absent on the board; either is read, never a FAIL.
HP9   (information, NOT REACHED under D1 b) real third-party pads: none on the board; registered R-USB-PAD-REAL.


18. THE SITTING AND ITS EXPECTED OUTCOMES
-----------------------------------------

OP-18.1 WHAT THE PC DECIDES (so the board is asked only for the rest, his rule): every verdict and the projection on the corpus (T-SEL, T-PROJ), the Competition Pro through the slot path (T-CPRO-EQ), the several-pad OR, deferral, re-send and unmount sequences (T-PADGLUE, T-CELLS-PA), the wire against the RP2040's order of calls (T-WIRE-PAD), the rule set and the stack (T-K-ELF), the OFF images (T-ID), the reader on
        every injected failure (T-READER), the receiver's verdict from its bytes (T-RECV). WHAT ONLY THE BOARD KNOWS: that the named pad still works through the slot path on the real device (HP3), the receiver's verdicts agreeing with the PC on the real bytes (HP2), the worker's real time for the selection (HP4), rule L (HP5), the replug behaviour (HP6, HP7), and the guest's reading (his answers). [his D1 b]
OP-18.2 ONE VISIT, ONE BOOT (the Italian sheet is docs/gate1/sitting_plan.txt; the images are built at Gate 3 and their names and sha256 are the run sheet's): the image is F + HOST + KBD + PTR + PAD, the shipped configuration with drives off, as R0574's boot 1; no probe boot (the drain is R0574's and unchanged; HP6 of R0574 is read there). The devices: the keyboard receiver, the wired Logitech mouse
        046d:c05a, the Competition Pro COLD-PLUGGED before power (sockets as S2b: mouse upper blue, receiver upper black, Competition Pro lower black), the Pico plugged and idle. The steps: Spooky Town for rule L up to "menu opened"; the Workbench diskette (pointer and buttons as R0574, a regression); the joystick title (the Competition Pro moves and fires); the Competition Pro unplugged and replugged on the lower blue (HP6);
        the RECEIVER unplugged and replugged (HP7); the keyboard typed on the receiver WHILE a direction is held on the stick (no change of the guest's direction: OP-12.4). [R0574 MJ-16.2's sockets and form; CONV]
OP-18.3 EXPECTED OUTCOMES, decided before the sitting (the reader's table; "equal" = the board's PADCLS record equals the host prediction for the same bytes):
  | reading                                                                              | expected                                             | verdict if not                                  |
  | Competition Pro first enumeration (cold)                                             | hid rd=named; no dev vid 0x0738; pd_map 1            | FAIL (HP1; R0574's FP14, FP15, FP21)            |
  | Competition Pro: pd_rep, pd_chg after the stick and the fire moved                   | > 0 both; px_rid 0; pd_lost 0; pd_drop 0             | FAIL                                            |
  | receiver if1 PADCLS (slot of the receiver)                                           | equal to the prediction of OP-12.2 [PENDING S3b]     | FAIL                                            |
  | receiver if2 PADCLS                                                                  | equal to the prediction of OP-12.2 [PENDING S3b]     | FAIL                                            |
  | px_walk                                                                              | = the number of non-named 3/0/0 interfaces enumerated (receiver: 2 per enumeration, doubled by the replug; the Competition Pro is named and not walked) | FAIL |
  | px_mount - px_unmount at the end                                                     | = 1 (the Competition Pro, attached) + the number of DRIVEN receiver interfaces present (0 if neither is a joystick) | FAIL                  |
  | pd_unsup                                                                             | 0                                                    | FAIL (a frame for a refused interface)          |
  | a held stick direction while the receiver's keyboard is typed on                     | the guest's direction unchanged (his answer); SW_STATE count unchanged by the typing | FAIL (a take-over)                |
  | dt of every PADCLS record                                                            | <= 2,000 us                                          | FAIL                                            |
  | rule L, Spooky Town, up to "menu opened"                                             | lead_min_us >= -5,000 us every window, throttled 0   | FAIL                                            |
  | stk, dead, FATAL, flip-mbox warning, kb_drop, pt_drop, pd_drop, kbd_seq_gaps         | as R0574's reader                                    | FAIL                                            |
  | the mouse pointer and buttons, the keyboard (regression of R0574 and R0573)           | as R0574's reader                                    | FAIL                                            |
  | px_prj, px_or, px_defer, px_flush, px_dt_max, a driven interface with pd_rep 0       | any                                                  | INFORMATION                                     |
  | INVALID (repeated once): no "[USBH] boot start="; two image banners; the banner lacks " usb-pad=on"; a wrong sha; late capture; a log shorter than two minutes without FATAL; the Competition Pro not plugged before power (his answer, and the log cross-check of MJ-16.3).
OP-18.4 THE FORESEEN FAILURES (FP-n, each injected on the PC before an image is delivered, as MJ-16.4): FPA the receiver's interface walked into the LIVE slot (the Pico's defect): the real pad goes silent; FPB the Report ID unchecked: a foreign report moves the pad; FPC the projection not expanding a Pop: wrong offsets; FPD a direction stuck after a deferred release (the dirty flag lost); FPE a SEQ gap by a word sent without room;
        FPF the OR replaced by "last pad": a held fire released by the other pad's report; FPG the slot leaked at removal: the ninth pad refused after replugs; FPH a refused interface sending 0x06: the real pad's switch state cleared; FPI dt off the scale (a runaway loop on a long descriptor); FPJ the prediction row wrong (the reader's table disagrees with the C unit on the corpus); FPK the named device walked and asked (the rule 2 regression); FPL a PADCLS record
        counted on the wrong verdict; FPM px_walk counting the named device. Each has its PC injection and a signature; the cases declared NOT SEPARABLE are listed at Gate 3 as R0574's were (FP5, FP6, FP9, FP18, FP28, FP29).
OP-18.5 WHAT THE BOARD CANNOT SHOW (declared, his D1 b): any pad other than the Competition Pro; XInput; a pad that drops or changes identity at the request; a pad that needs a vendor request; the OR with a real second pad (the OR is shown on the PC by two corpus pads and on the board by NOTHING). [R-USB-PAD-REAL]


19. THE REGISTER (rows this release opens, carries or closes)
-------------------------------------------------------------

R-USB-OTHERPAD            CARRIED then CLOSED AT FREEZE only as far as D1 b allows: driven by the rule on the PC; on the board the Competition Pro and the receiver's two interfaces; his decision at the milestone's closure whether that is enough (AT-9).
R-USB-PAD-REAL (new)      "tutti i joystick standard" not proven on real third-party pads (his D1 b); trigger: a pad of his, or a pad's descriptor in any log; closes by a sitting with that pad.
R-USB-PAD-IDENT (new)     asking an unknown pad for its descriptor may change its identity (the Competition Pro lesson, HP1); not proven absent for pads; a pad that leaves at the request is recovered without a descriptor and is unsupported; trigger: a pad that does.
R-USB-PTR-MULTI           SPLIT: pads CLOSED (per-pad slot and OR, OP-6.4, OP-7); a second mouse STANDS as R0574 wrote it.
R-USB-TWOPLAYER           carried (opened at Gate 0): two players, new architecture (ADR-0034, the packet contract); not R0576.
R-USB-PAD-DPAD (new)      a pad whose cross is four buttons or the D-pad usages 0x90-0x93 is refused (STRUCT); trigger: a pad that needs it.
R-USB-PAD-MULTICOLL (new) only the first joystick collection of a descriptor is driven (OP-4.5).
R-USB-PAD-LONG (new)      a descriptor above 1,024 bytes is refused (LONG); trigger: a logged one.
R-USB-PAD-EXTUSAGE (new)  a descriptor with 4-byte usages in its joystick collection is refused (EXTUSAGE); and USAGEQ for more than 16 Usage items before one Main; trigger: a logged one.
R-USB-PAD-SILENT (new)    a driven interface that delivers nothing (a pad waiting for a vendor request) is not driven by this path (OP-7.9).
R-USB-PAD-STICKS (new)    only the first X/Y of a pad is read; a worn off-centre pad reads as held (OP-8.3).
R-USB-PAD-PICO (new)      the Pico keeps defects W1-W5 and the live-map overwrite (main.c:347) until its next reflash; a later release may adopt am_hid_select there (no edit of the walk), with its own text. (Under Domanda 6 b this row becomes: fixed at the next reflash.)
R-USB-HATORIGIN, R-USB-PTR-CPI, R-USB-CPRO-CAUSE, R-USB-PTR-DROP (R0574's)   carried; the threshold C-PAD2 is carried as his convention (Domanda 5).
R-DM-FWHASH               carried (the RP2040 is shown unchanged by the compiled units, not by hash).


20. GATE 3'S ORDER OF WORK AND THE READINGS GATE 3 OWES
-------------------------------------------------------

OP-20.1 BEFORE ANY CODE: R0574 frozen and merged to main (rule 3, rule 4); the re-base note (every cited line re-read at the base; each shift recorded); the S3b log read (section 12 closed, HP1 read); his answers to Domande 5 and 6 recorded; ADR-0090 A5 and ADR-0093 A2 ratified after the blind Gate 2.
OP-20.2 ORDER: tests first (T-SEL, T-PROJ, T-CPRO-EQ on the unit; they fail on an empty unit), then the unit, then T-PADGLUE and the glue, T-WIRE-PAD, the K lists and their mutants, T-ID, the reader, the full verify, the images, the run sheet. Each foreseen failure of OP-18.4 injected before the image is delivered.
OP-20.3 READINGS OWED, each recorded: the aarch64 sizeof(am_pad_map_t) and of usbh_state_t; the objects of am_hid_descriptor.o and am_hid_select.o against K1-K8 (K4's zero sections; K2's zero indirect calls; a struct clear turned into memset/memcpy: MJ-5.8's one thing a compiler could do); the stack chain of the new path; the host instruction count of the worst corpus case (OP-10.2's estimate against a count); the shifts of every
        cited line of R0574's code; whether R0574's tests call usbh_kbd_publish by name (MJ-13.1's N-6 note) and whether any R0574 test asserts a clause amended in OP-13 (each amended where it lives).

21. NEW ARCHITECTURE, OPEN POINTS
---------------------------------

OP-21.1 NEW ARCHITECTURE, for the coordinator's model decision (rules 10-13): (1) THE WALK MOVES TO CORE 3 (K range, am_hid_descriptor.o): R0574's A4.2 anticipated it as a list change; the walk was written for a firmware loop, not for the worker's rule set, and K1-K8 are re-checked against it (OP-14); (2) A NEW PURE UNIT, am_hid_select, a Pi-only wrapper over a shared unit: a pattern this project has not used (the units so far are shared whole or core-0's); its relation to
        ADR-0034 A2.3's one-copy rule is the content of Domanda 6; (3) THE PAD IS NOW STATE WITH DEFERRAL (a dirty word), where R0574's pad and its argument were events of a continuous device: it amends a ratified clause's reasoning (MJ-8.5 (b)) and a wire duty (A1.4's reading of "restated"); (4) per-pad slots and the OR on the shared SW word. None changes the packet contract, the machine or the guest. The recommendation: Gate 2 on Opus
        (gate-architecture-review), because (1)-(3) are new mechanisms in an architecture whose two prior reviews each found a defect in a rule set (R0573's review_1 B1, R0574's C1-C2); Gate 3 stays Sonnet unless Gate 2 finds a third range or a changed K rule meaning. THE COORDINATOR DECIDES.
OP-21.2 OPEN POINTS: (O1) section 12 and HP1, [PENDING S3b]; (O2) Domanda 5 and Domanda 6 (his); (O3) whether R0574's S3b changes any clause cited (re-base note); (O4) the figures marked [INF] (sections 6.5, 10.1, 10.2) are estimates until Gate 3; (O5) the exact usb_state size and K8's chain; (O6) R-USB-PAD-REAL: the milestone's closure with D1 b's gap is his; (O7) 0738:2217's descriptor is still not on record (R0574's HP9 reads it if it appears).
