# R0576 Gate 0 research - R-USB-OTHERPAD: every standard USB HID joystick on the Pi 4's own USB

Date 2026-11-30. Model in force: Sonnet 5.5 (claude-sonnet-5-5), no subagent, no deviation (decision in section 9).
Branch `r0576-gate0` from `main` 7b1616e4. R0574 (P5) is read, read-only, from branch `r0574-gate0` head 12d771b4 (worktree
/home/francesco/aminds-build/r0574-gate0-wt); it is NOT on main. Nothing in `src/` changes at Gate 0; nothing was run on the board; no board result is claimed.
One host probe was run on the PC (section 3.5, `docs/gate0/walk_probe/`) on the shipped, unmodified walk.

Grades: [REPO f:l] this repository at main 7b1616e4; [R0574 f:l] R0574's branch at 12d771b4; [HID] HID 1.11 (text layer
/home/francesco/aminds-build/ref-notes-usb/spectxt/hid1_11.pdf.txt, "p." = the text layer's PAGE marker, a PDF index, "l." its line); [HUT] HID Usage Tables 1.7 (same folder,
hut1_7.pdf.txt); [OBS] a board or PC observation on record; [PROBE] this release's host probe; [INF] inference of this record; [CONV] a convention proposed, with its reason
(Manifest 7.2); [EXT] hypothesis-grade outside knowledge, never used to decide. The two HID texts carry the SHA-256 pinned by ADR-0088 S1 (recomputed at R0574's Gate 0;
not recomputed here). Circle, Linux, U-Boot, WinUAE, vAmiga: not consulted (no subject of theirs: this release has no controller, PCIe or chipset subject).

## 0. What the release is

His words, 2026-11-26, after R0574's ratification: "Ok comunque vorrei che alla fine funzionino tutti i joystick usb standard" [REPO NATIVE_USB_INPUT_MILESTONE_STATE.md:86, row R-USB-OTHERPAD].
The row: the milestone closes only with every standard USB HID joystick driven; "standard" = a joystick by its report descriptor, "the Pico's rule today: a hat or an X/Y pair and at least
two buttons" [row; verified in 1.1]; planned after R0574 and before P6; it uses the descriptors R0574 logs (at most 256 bytes); the receiver 3151:4011's two unknown 3/0/0
interfaces are read first so they cannot take the joystick's place; non-HID pads (XInput) outside "standard" unless he says otherwise, and he is asked when this release opens.
R0574's E1 a ("a: solo Competition Pro (Recommended)", 2026-11-26) is the price this release pays [R0574 specs/usb_mouse_joystick.md:17-18, MJ-7.12, MJ-17].

## 1. What the Pico/RP2040 does today for joysticks, and what is shared

1.1 The classifier. `am_hid_descriptor_walk` returns ok iff `(hat.found || (axis_x.found && axis_y.found)) && button[0].found && button[1].found`
[REPO src/hal/usbhid/am_hid_descriptor.c:281-285]; the header states the same: "A descriptor with neither a hat nor an X/Y axis pair, or with fewer than two buttons, yields ok == false"
[REPO src/hal/usbhid/am_hid_descriptor.h:119-120]. (The register's citation `am_hid_descriptor.h:119-122` is correct: lines 119-122 are that sentence and the next two.)
It never looks at the collection's usage (Joystick, Gamepad, Mouse...) nor at the Input item's flag bits (Data/Constant, Array/Variable, Absolute/Relative): `take_input` takes only
the global state and the usage queue [REPO am_hid_descriptor.c:102-153], and `AM_RI_MAIN_COLLECTION` is never examined (:259-271). It finds ONE hat, ONE X, ONE Y, and the FIRST TWO buttons of the Button page,
each by bit offset and width, with the hat/X/Y logical ranges READ from the descriptor [REPO am_hid_descriptor.h:84-108; am_hid_descriptor.c:114-147].
1.2 The mapping to the Amiga (declared, owner Francesco, C-PAD1/C-PAD2/C-PAD3 [REPO am_pad_report.h:9-19, am_pad_report.c:73-91]):
- the hat, 0 = up and increasing clockwise (no primary source: HID and HUT do not give the hat's origin [R0574 docs/gate0_research.md 2.2]; inherited [CONV]), normalised by the descriptor's own logical minimum,
  diagonals close both switches; a value outside the logical range, or a hat the report does not carry, is the null position [REPO am_pad_report.c:58-71,151-171];
- X and Y as two switches each: "pushed" is the outer QUARTER of the full logical range at either end, `quarter = (max - min) / 4`, closed iff `v <= min + quarter` or `v >= max - quarter`;
  for 0..255 that is 0..63 and 191..255, that is a deflection from the centre of about half of the half-travel [REPO am_pad_report.c:104-120]; low Y = forward (HID Y grows downwards) [:173-192];
  a degenerate range (max <= min) closes nothing; signed axes are sign-extended by field width [:92-102]; the hat and the axes are ORed [:151-192];
- fire 1 = the first Button-page field in descriptor order, "button 2" = the second [REPO am_hid_descriptor.c:141-147; am_pad_report.c:194-203; am_pad_report.h:13-19]; any non-zero value of the field counts;
- on the Amiga side SW_STATE bit4 (button 1) pulls CIAA PA7 low (the joystick is the second port) and bit5 (button 2) pulls pin 9 (the pot line) [REPO src/machine/am_pointing_model.c:227-245, 185-212];
  the mouse is the first port: `AM_PTR_PORT 0` = JOY0DAT/J12, `AM_SW_PORT 1` = JOY1DAT/J11 [REPO include/aminds/am_pointing_model.h:60-76].
1.3 The RP2040's flow [REPO firmware/rp2040/src/main.c:307-358, 396-409]: a HID interface whose protocol is neither keyboard nor mouse is walked from the descriptor TinyUSB hands to the mount callback;
accepted -> `am_hid_mount_add` on its own tracker (the first interface gives DEV_STATUS attached|SWITCH 0x03), refused -> DEV_STATUS with bit 2 (0x06, "unsupported") and no report requested;
each report -> `am_pad_report_to_sw`, SW_STATE sent only when the 6-bit word changes; no floor, no once-a-second repeat for a pad (the pointing device's duties alone) [R0574 docs/gate0_research.md 3.2].
**Defect of the Pico's path, found here:** the call is `am_hid_descriptor_walk(desc, len, &g_pad_map)` straight into the LIVE map [REPO main.c:347]; the walk resets the map first [REPO am_hid_descriptor.c:169-191],
so a later non-pad 3/0/0 interface (the receiver's if1/if2 are exactly that) that gets walked while a pad is mounted overwrites the pad's map with a refused one and the pad goes silent
(`am_pad_report_to_sw` returns 0 when `!map->ok`, am_pad_report.c:129). The Pi path must walk into a scratch map per interface (design item for Gate 1; the Pico is not reflashed in this milestone, so this is not fixed there).
1.4 Shared units (R0566 moved them to `src/hal/usbhid/`, ADR-0034 A2.3): am_hid_descriptor, am_pad_report, am_pad_quirk, am_hid_mount, am_mouse_report, am_packetizer are compiled by BOTH the RP2040 firmware
[REPO firmware/rp2040/CMakeLists.txt:6-7, 27] and, with AMINDS_USB_PTR, the Pi image [R0574 src/hal/rpi4/CMakeLists.txt:1104-1113]. On the Pi today (R0574) the walk runs on CORE 0 only, once, at boot, on the stored
Competition Pro descriptor [R0574 src/hal/rpi4/usb_boot.c, "MJ-10.1" block]; core 3 receives the finished map through the `ptt` cell [R0574 src/hal/rpi4/usb_cells.h, usb_ptt_t].
The host tests: `tests/hal/usbhid/test_rp2040_firmware.c`, `releases/R0472_Joystick_Delivery_Path/tests/host/test_pad_quirk.c` [REPO; both reference am_hid_descriptor_walk].

## 2. What R0574 does (at 12d771b4, Gate 3 done, S3b pending)

2.1 Recognition of the Competition Pro: by VID:PID, ONE source, `am_pad_quirk.h` (0x0079:0x181C, descriptor 123 bytes) [REPO am_pad_quirk.h:27-31]; core 0 publishes vid/pid and the walked map in the `ptt` cell before ctl.start
[R0574 usb_boot.c MJ-10.1 block]; core 3 `usbh_named(vidpid)` compares against the cell, "No VID:PID literal is spelled in the worker's range" [R0574 usb_enum.c:1000].
2.2 The cold-start rule (HP2): for the named device E15 never requests the report descriptor, at any enumeration: the record `hid ... rd=named` [R0574 usb_enum.c:1046-1047; usb_boot.c format "named"].
Why: at S2b the Competition Pro dropped off the bus at its descriptor request (hid rd=dropped cc=6, gone detach, 4 enumerations of 4) and came back as 0738:2217 with a 49-byte descriptor, then as 0079:181c after an unplug when the request was skipped
[OBS releases/R0568_USB_Enumeration/docs/gate4/s2b_usbh_records.txt #29-#36, #54-#59 (the grep above)]. HP2: "With rd=named on the FIRST enumeration after a COLD plug the Competition Pro stays 0079:181C" [R0574 specs/usb_mouse_joystick.md:658];
it is read at S3b (a cold boot with the pad plugged before power-up); a dev record with vid 0x0738 REFUTES it and FAILS the boot [R0574 spec:646-647, 698, 702-703]. NOT YET OBSERVED.
2.3 Every other class 3/0/0 HID interface (MJ-7.12): `pk` stays 0, `pd_other++`, the pipe is armed and its reports counted and dropped, no frame to the guest [R0574 usb_enum.c:1095-1109 (`usbh_ptr_classify`), spec MJ-7.12];
its report descriptor IS requested (E15, the learned late-drop list unchanged) and, when the request completed, dumped: `rdesc` records, 16 bytes each, at most 16 records = the first 256 bytes, with the total length in `len=`,
the byte sum checkable against the existing `hid ... rdsum=` record [R0574 usb_enum.c:1011-1031 (`usbh_rdesc_dump`), usb_boot.c RDESC printer, spec MJ-9.1-9.4]. Not dumped: a skipped, dropped or STALLed request; the named device; keyboard/mouse interfaces (3/1/x).
2.4 Ports: the mouse (boot class 3/1/2) -> PTR_* frames -> the first port; the pad -> SW_STATE -> the second port [R0574 spec MJ-19.4; REPO am_pointing_model.h:75-76]. One mouse converter, one `P.map`, one `pad_sw_last`, one pad tracker: two pads or two mice
give "spurious edges", registered as R-USB-PTR-MULTI, "not fixed" [R0574 spec:755-756, 786; usb_host.h:465-471]. A mouse plus a joystick is the ordinary case (two trackers, one wire, one SEQ stream).
2.5 The wire for a pad: DEV_STATUS 0x03 at mount, SW_STATE on change only, DEV_STATUS 0x02 at unmount, 0x06 for a refused pad, NO floor, NO repeat [R0574 spec MJ-7.14; usb_ptr.c:122-153, 285-292]; the arm test needs 5 free bytes (`PTR_NEED_PAD`) [usb_ptr.c:27].
Pad pipes are `pk == 2`; a pad report is copied (at most 64 bytes) before the re-arm [usb_ptr.c:232-292].
2.6 Observed devices behind the hub at S2b/S3a: the wired mouse 046d:c05a (3/1/2); the receiver 3151:4011 (FS, hub port 3): if0 3/1/1 (boot keyboard, rdlen 59), if1 3/0/0 (ep 0x82, mps 16, rdlen 177), if2 3/0/0 (ep 0x83, mps 8, rdlen 20); the Competition Pro as above
[OBS logs/r0568_s2b_usbhost.log `hid`/`dev`/`if` records #20-#26, #34-#36, #57-#59; logs/r0573_s3a_f.log #13-#19, identical rdlen/rdsum in every enumeration of the receiver: 59/0xdb3, 177/0x271d, 20/0x6ba].

## 3. The HID standard, and how to classify "a standard joystick"

3.1 What the standard says [HUT 1.7]: Generic Desktop page (0x01) Table 4.1 p.37 defines Joystick 0x04 (CA), Gamepad 0x05 (CA), Multi-axis Controller 0x08 (CA), X 0x30, Y 0x31, Z 0x32, Rx/Ry/Rz, Hat Switch 0x39 (DV), D-pad Up/Down/Right/Left 0x90-0x93 (OOC) (l.1156-1160, 1182, 1221-1224).
"A joystick minimally consists of two variable axes (X and Y) and two buttons"; "a game pad minimally consists of a thumb-activated rocker switch that controls two axes (X and Y) and has four buttons. The rocker switch consists of four contact closures"
(p.37, l.1296-1312). The hat is "a variable ... with a NULL state" (p.40, l.1397-1403). Section 3.5.3 (PDF p.29, l.1050): "Typical system software will search for application collections tagged with either a Joystick or a Game Pad Usage";
a mouse is searched as a Mouse application collection (l.1046-1049). D-pads "are typically defined as a pair of X and Y axes contained in a logical Pointer collection", but may be declared as four single-bit D-pad usages, "for the same control" as the axes (p.48, l.1639-1642).
Game pad buttons: Button page 0x09, "Button 1 is the easiest for the user to access", "Button 0 is the primary" (the text mixes 0 and 1) (p.84, l.2677-2687); "an application should assume that if more than one button is pressed ... the lowest Button is" (l.2682-2684).
3.2 The report descriptor [HID]: no boot protocol for a joystick (Appendix B has the keyboard and the mouse only; R0574 G0 2.2); every top-level collection "must be an application collection and reports may not span more than one top level collection" (p.67, l.2884);
"a keyboard with an integrated pointing device could be defined as two different application collections", data reports "at least one report ID per application" (p.43, l.1648-1654); with Report IDs "all reports include a single byte ID prefix" (8.1, R0574 G0 2.2).
Items: short item size code 3 = 4 bytes (6.2.2.2, R0574 G0 2.2); a Main item takes a new report structure from the item state table, Locals are cleared, Globals stay (p.26, l.660-668); **Push and Pop save/restore the item state table** (p.26, l.678-684).
Appendix D.1 gives an "Example Joystick Descriptor" (Joystick application, X Y 8 bits signed, a hat of 4 bits with null state, buttons) which uses Push/Pop (l.3195-3240, p.74-75).
3.3 A robust classification, in two layers [INF, to be taken or changed at Gate 1]:
 (L1) is it a joystick? The top-level application collection's Usage Page 0x01 with Usage 0x04 (Joystick) or 0x05 (Gamepad) (HUT 3.5.3), on an interface of class 3 whose subclass is not a boot subclass; a Mouse (0x02), Keyboard (0x06), Keypad (0x07), a Consumer page 0x0C collection,
 or a vendor page (0xFF00..) is NOT a joystick whatever its fields;
 (L2) can the Amiga's six switches be driven from it? the Pico's structural rule (a hat or an X/Y pair, and two buttons), as ratified (C-PAD1 as extended 2026-10-03), plus possibly the four D-pad usages 0x90-0x93 or buttons used as a D-pad
 (a pad whose cross is four Button/D-pad bits, in no hat and no axis, is refused today and would stay refused unless he agrees to widen it: a design question for Gate 1, listed in the questions only if the sitting's pads need it).
The Pico's rule is L2 alone; L1 is what keeps the receiver's if1/if2 (possibly a report-protocol mouse or consumer-control interface) from being driven as a joystick (section 3.5).
3.4 Composite devices and several reports: a receiver with a keyboard and pointer/consumer interfaces presents several interfaces (3/1/1 + 3/0/0 + 3/0/0 here, [OBS]); a single interface may also carry several report IDs, one per application collection (3.2).
The shipped walk keeps a single `report_id` (the LAST `Report ID` it sees [REPO am_hid_descriptor.c:222-233]) and takes the first matching field wherever it is, and `am_pad_report_to_sw` skips the first byte if `report_id != 0` but never CHECKS it equals the report's own ID
[REPO am_pad_report.c:140-149]. So a descriptor with a button report under ID 1 and a hat report under ID 2 yields fields of two reports under ID 2 [PROBE 3.5], and a report of another ID on the same pipe is decoded as the pad's.
3.5 Probe (host, shipped walk, unmodified, `docs/gate0/walk_probe/`): (a) the boot-mouse descriptor of HID B.2 in report-protocol form (X, Y relative, three buttons) is ACCEPTED as a pad (ok=1: x, y, buttons 1 and 2 found), because the walk reads neither the collection nor the Relative flag;
 (b) HID D.1's example joystick is accepted with the right offsets (hat at bit 16, buttons at bits 20 and 21; Push/Pop ignored does no harm here because the fields of interest precede the Pop); (c) a descriptor with two Report IDs mixes fields of both reports under the last ID (ok=1, report_id=2, buttons from report 1's offsets).
 These are facts about the unit, not about the receiver: the receiver's descriptors are NOT known (section 4).
3.6 Analogue sticks to digital: the project's convention is the quarter (1.2); HID does not define a dead zone (the standard says drivers "linearize" and applications interpret, HUT p.37, l.1297-1303). The quarter is the project's, declared and his ("continua", 2026-10-03) [REPO am_pad_report.c:73-86].
A pad with several analogue sticks (X/Y, Z/Rz, Rx/Ry): the walk takes the FIRST X and the FIRST Y only; a pad whose first X/Y are not the left stick or whose cross is on the hat while the first X/Y are a noisy stick (a worn pad rests off-centre by more than a quarter) is read as the ORed sum.
d-pad as hat: handled; as axes: handled (the axes ARE the cross on many cheap pads, the Competition Pro among them [OBS R0472 sitting 1: "the stick is digital on X and Y", the hat never moves]); as buttons or D-pad usages: not handled (3.3 L2).
3.7 Interface class: a pad advertises class 3, subclass 0, protocol 0 [OBS S2b #36, #59]; a pad that advertises a BOOT subclass (1) would be classified by R0573/R0574 as a keyboard or a mouse before any descriptor is read [R0574 usb_enum.c:1077-1085 "p->cls[1] == 1 && p->cls[2] == 2"]; rare, and not testable without the pad: noted, no action.

## 4. The evidence from his devices

4.1 On record, descriptors: the Competition Pro's 123 bytes (stored) [REPO am_pad_quirk.c]; the 0738:2217 identity's descriptor is NOT on record (length 49, sum 0x9a8 only) [R0574 G0 4.3 (b)]. No `rdesc` record exists in any board log (grep -a over /home/francesco/projects/Aminds/logs: none),
and no `ifx` record in r0568_s2b_usbhost.log or the four r0573_s3a logs; there is no r0574* log yet (S3b is tonight's). So NOTHING on file shows the bytes of the receiver's if1 (177) and if2 (20).
4.2 The receiver 3151:4011: three interfaces; only if0 (3/1/1) delivered anything: 138 reports at S2b; if1 and if2 delivered 0 [OBS R0574 G0 0.2, s2b_record.md]. What they are is NOT KNOWN: the lengths (177 and 20 bytes) and endpoint sizes (16, 8) are all the record has.
 It is common for a wireless keyboard/mouse receiver to carry a pointer, a consumer-control or a vendor interface behind the boot keyboard [EXT, not verified: a hypothesis only]. R0574's own text states the risk: the walk "accepts any descriptor with a hat or an X/Y pair and two buttons,
 whatever the collection's usage, so a mouse-like or consumer-control interface could be accepted as a pad and, with ONE pad state, could take the place of the real joystick" [R0574 spec MJ-7.12]. The probe (3.5 a) shows the first half is true of the unit.
 These two descriptors will be in the S3b log as `rdesc` records (HP9/HP10); they must be decoded on the PC with the shipped walk and by hand BEFORE R0576's Gate 1 fixes the classification.
4.3 Other pads of his: the only joystick on record is the Speedlink COMPETITION PRO EXTRA USB; the R0472 history says the first pad tried on the Pico (sitting 1) was never mounted and lists "an Xbox-style pad in XInput mode uses a vendor class" among the possible causes without concluding
[REPO releases/R0472_Joystick_Delivery_Path/docs/gate4_sitting1.md:49-50]; the make and model of any other pad he owns or wants are NOT KNOWN: a question (Q1).
 Pads of the Competition Pro's family (DragonRise-type "Game Controller for Android", 0079:xxxx) are reported to change mode with the host's request sequence [EXT per R0472 diag 1 H2, unsourced]: this is the most likely class of his other cheap pads, and the HP2 lesson applies (section 7.3).

## 5. Dependency analysis (rule 3, 4) and the declared regions (expected; Gate 1 declares them)

5.1 Foundation: R0574 is NOT frozen and NOT on main (Gate 3 done, S3b pending). R0576 builds on its unfrozen artifacts: usb_ptr.c, the `pk` field, the `ptt` cell, the stat words `pt[29]`, the `rdesc` records, usbh_named, usbh_ptr_classify, the K range extended by A4,
the ADR-0090 A4 and ADR-0093 A1 texts, the spec MJ-n.m. Per CONCURRENT_RELEASE_PROTOCOL rule 3 (first bullet: "neither builds on the other's unfrozen artifacts") and rule 4 (integration serial, in ID order): **R0576's Gate 3 is cut from main only after R0574 is FROZEN AND MERGED**;
Gates 0-2 (texts only) may run now, as R0574's did beside R0573 (R0574 G0 5.2), with a re-read note if R0574's Gate 4 changes a clause. Integration order: R0574 -> R0576.
5.2 Expected touched regions (all shared with R0574's, so R0576 is sequenced, not concurrent): usb_ptr.c (the pad glue: per-pipe maps and states), usb_enum.c (classify at E16; the walk at E15's completion; the late-drop interplay), usb_host.h and usb_cells.h (the pipe's or the slot's map storage; stat words; `ptt` stays for the named pad),
usb_boot.c (the printer's counters), the AMINDS_USB_PTR block of src/hal/rpi4/CMakeLists.txt (am_hid_descriptor.c moves from core 0's default flags to the K range's: `-fno-jump-tables` and the rest), tests/check_usb_worker.sh and tests/usb_worker_scan.py (the K range's closed lists: K1 entries, K3 callbacks, K4 size-0, K8 table),
the spec/ADR texts (ADR-0090 A5? ADR-0093 A2?: the letters depend on what lands first), new tests under releases/R0576_USB_Other_Pads/tests/. Not touched: the machine, the chipset, the pointing model (unless Q3's option b is chosen: then ADR-0034 A1 and the packet contract change), the F12 menu, the RP2040 firmware (never reflashed).
5.3 One change to R0574's RATIFIED design would be needed by R0576, none before R0574 merges: the pad glue's single-map design (`P.map`, `pad_sw_last`, `pmnt`, `ptt.maplen == sizeof(am_pad_map_t)` as the only map source) is generalised; MJ-7.4 (pad pipe = named device only), MJ-7.9 (4), MJ-7.12 (other joysticks not driven) and R-USB-PTR-MULTI
are amended by a later amendment (A5/A2), exactly as R0574 itself planned ("a Native USB release before the milestone closes ... uses the logged descriptors", MJ-7.12). R0574 needs no change to merge.

## 6. Where the walk runs: core 3, and the K range (risk 1)

6.1 The descriptors of unknown pads exist only on core 3 at E15's completion, in the 2,048-byte control buffer [REPO src/hal/rpi4/usb_host.h:50 `USBH_BUF_CTL_LEN`; R0574 G0 2.3], and they are overwritten by the next control request. So the walk must run on core 3 (R0574's D-B, which R0574's own research
recommended for any generic pad: "Needed ANYWAY for any generic pad" [R0574 G0 4.4 D-B]); sending the bytes to core 0 would need a reverse mailbox and core-0 code outside the per-line loop (rule L: nothing per line on core 0) and is new mechanism: not proposed.
6.2 Bounds: the walk's loop ends with the descriptor's own length (at most the 2,048-byte buffer: a 16-bit wDescriptorLength cannot exceed 65,535 but the buffer caps what is read) and its only arrays are `usage[16]` and the state struct (about 60 bytes) [REPO am_hid_descriptor.c:47-68], so its stack is far below the 4 KiB bound
of the worker (ADR-0090 D4 U12: "stack chain and high-water mark at most 4,096 bytes", docs/adr/0090-native-usb-host-stack.md:1106) [INF, to be measured by the checker]. It runs once per enumeration, never in a poll, so it cannot affect the worker's ~76 us step [R0574 G0 6.2].
6.3 The K range rules the walk must meet (ADR-0090 D4 U1-U12 as amended by A3 for the K range; A4 for R0574's units): no `.rodata*` section of size greater than 0 in the K objects (the walk has no const table and its `switch`es need `-fno-jump-tables`, already the K flags), no `br`/`blr` but the one formed callback,
no memset/memcpy (the walk zeroes by hand: am_hid_descriptor.c:165-191, the same for the probe), closed call graph (K1's list gains the walk's entry), stat words and the K8 table [REPO docs/adr/0090-native-usb-host-stack.md:300-362; R0574 usb_ptr.c:1-10]. `am_pad_quirk.o` (123-byte const table) stays core-0-only, as R0574 already ruled (K1 must not list a function of it).
6.4 Rule L: the core-0 cost of other pads is the drain of the SW_STATE frames that change (a few a second) plus DEV_STATUS at plug/unplug: smaller than R0574's 125 PTR_BTN frames a second already measured at its S3b (HP6, pending) [R0574 G0 6.2, 7.2; spec HP6]. R0576 owes its own rule-L reading on its own image, as R0574 does ("the amenders owe it").
6.5 Per-pipe storage: one `am_pad_map_t` (about 56 bytes: ok, report id, hat 4+8, buttons 2x4, X 4+8, Y 4+8 with alignment; `ptt.map` reserves 64 [R0574 usb_cells.h]) per pad pipe plus one `last` state byte; with USBH_PIPES 4 x USB_SLOTS 8 = 32 pipes at most [REPO usb_host.h:54, usb_cells.h:33], bounded storage in `usbh_state` as K4 requires [R0574 usb_ptr.c:1-10]. Exact size to be measured at Gate 1.

## 7. Risks on the device side

7.1 A pad that stalls or drops at GET_DESCRIPTOR(report): the project's rule 2 (ADR-0090 A2.1): a disconnect within `USBH_DROP_MS` (1,000 ms) of the request records the VID:PID in a RAM list of 8 (empty at every boot) and the next enumeration skips the request ("rd=skip") [R0574 usb_enum.c:978-996; usb_host.h:351, 327; OBS #29-#35, #57]. A pad so recorded has NO descriptor on that boot and cannot be driven from a descriptor:
it is unsupported (DEV_STATUS 0x06) unless it joins the named devices with a stored descriptor read on a PC (as the Competition Pro, C-PAD3), which needs a core-0-built map (K4: no table on core 3). Whether such a pad exists among his is unknown (Q1).
7.2 Devices that need SET_IDLE/SET_PROTOCOL: a joystick has no boot protocol, so SET_PROTOCOL is not for it (the Pico's comment: "supported only for a boot interface" [REPO main.c:340-345]); the Pico sends no SET_IDLE to a pad; R0573 sends SET_IDLE(0) to keyboards only [R0574 usb_enum.c:1077-1083]. A pad that stays silent until it receives a vendor request or a SET_REPORT/feature report
(some console-family pads do [EXT: unverified here]) cannot be driven by this path and would show as "driven, zero reports" (pd_rep == 0). Declared a limit, not a goal.
7.3 THE COLD-START LESSON (HP2): asking a device for its report descriptor changed the Competition Pro's identity once (0079:181c -> 0738:2217, a 49-byte descriptor), 4 times of 4; skipping the request kept it stable for 355 s of one session and the R0472/R0565 sessions [OBS, R0574 G0 4.2]. The cause is NOT proved (R0574 G0 4.3 (a)).
For R0576 every unknown pad MUST be asked (there is no other source of its descriptor), which is exactly the action that changed one pad's identity; the late-drop rule recovers the pad on the next enumeration WITHOUT the descriptor (7.1). So "all standard joysticks" cannot be promised for a pad that switches personality on the request;
the board shows which of his pads do (Q1). If S3b refutes HP2 (a 0738 dev record after rd=named), the diagnosis of that switch becomes a prerequisite for this release's whole premise.
7.4 A long descriptor: the dump stops at 256 bytes [R0574 spec MJ-9.1] but the walk needs ALL of it (hat/axes/buttons may sit after 256 bytes in a composite pad; the 2,048-byte buffer is the limit): R0576's walk runs on the buffer, not on the dump; the dump is for the PC-side decode of what was seen.
7.5 Several pads at once: with per-pipe maps and one SW_STATE word to the guest, the states are combined (OR) or one is chosen: Q3. DEV_STATUS attached/detached follow the tracker's none-to-one/one-to-none transitions [REPO src/hal/usbhid/am_hid_mount.h:34-55]; a joystick unplugged while another remains must not send detached.
7.6 The packet contract has ONE switch device: SW_STATE is one 6-bit word, DEV_STATUS bit1 = pointing/switch [REPO docs/adr/packet_contract_rp2040_pi.md:40; include/aminds/am_packet.h:49-50]; a second port for a second joystick is a change of the contract the Pico shares: NEW ARCHITECTURE (ADR-0034 A1), not pursued without his word (Q3 b).
7.7 Non-HID pads (XInput; Xbox 360/One use a vendor class, not class 3): would need a vendor-class interface driver and the init sequences of that family: new mechanism, outside HID "standard" [HID is class 3; REPO gate4_sitting1.md:49-50 for the vendor-class remark; the XInput protocol itself is not in the project's sources: [EXT]].
7.8 What would change R0574's ratified design: nothing before it merges (5.3). What S3b must tell first: (a) the `rdesc` records of the receiver's if1 and if2 (are they mouse-like? consumer? vendor?); (b) HP2's result (the identity stays 0079:181c on a cold start); (c) the `pd_other` count and whether any 3/0/0 interface other than the named pad's delivered reports; (d) rule-L reading with the three devices (the baseline).

## 8. What R0576 would do (the design space for Gate 1, [CONV] each)

8.1 Shape: option AMINDS_USB_PTR extended or AMINDS_USB_PAD (Gate 1's choice); default images byte-identical; one SEQ stream (R0573/R0574's wire); the Competition Pro keeps its named path unchanged (no request, stored descriptor, map from core 0).
8.2 At E15's completion for a class 3/0/0 interface that is not the named device: walk the control buffer into a SCRATCH map on core 3 (not the live one: 1.3); classify L1/L2 (3.3); if driven: the pipe becomes `pk = 2` with its own map slot; if not: `pk = 0`, counted (`pd_other`), the pipe armed and dropped as today, no frame (so a receiver's if1/if2 never takes a joystick's place).
8.3 Reports: SW_STATE only on change (per pipe), the Report ID checked against the map's ID before decoding (3.4), combined into one word for the guest (Q3 a) with attach/detach on the tracker's transitions.
8.4 Texts owed before code: an ADR-0090 amendment (K range: the walk joins; the rule 2 / named-device interplay unchanged), an ADR-0093 amendment (or R0574's A1 extended: the pad pipes), the spec (MJ-style numbering), ADR-0034 A2.4 annotation; a blind Gate 2; his ratification (ADR-0034 A2.4: "before any code").
8.5 Tests first (host): the shipped walk on every descriptor found (HID D.1; the Competition Pro's 123 bytes; the receiver's two when S3b gives them; descriptors of the pads he lists, read on the PC); a corpus of synthetic descriptors for each defect of 3.4-3.5; the K-range checker's mutants for the new entries; T-ID: default images cmp-identical; the sitting on the board is his alone.

## 9. Model decision (rule 10-14), once

Sonnet 5.5 at Gates 0-5. Candidates for "genuinely new architecture or state" examined: (1) per-pipe pad maps and a walk on core 3: the same pattern as R0574's glue (units unchanged, glue file, wire, counters), more entries in closed lists (K1, K3, K8): NOT new [as R0574 G0 5.5 (2)-(3)];
(2) a classification layer (L1) above the walk: new pure unit or a wrapper, host-testable: NOT new; (3) a second port for a second joystick (Q3 b): CHANGES THE PACKET CONTRACT shared with the Pico: new architecture, would escalate (rule 13) and is not recommended; (4) XInput (Q2 b): a vendor-class driver: new mechanism, a release of its own.
Named single escalations, as R0574: a Gate 2 finding that the K range needs a third range or a changed K rule; an unexplained rule-L finding; the identity switch (7.3) needing a new device mechanism: to `gate-architecture-review` (Opus) or `gate-deep-investigation` (Fable), that finding alone. This record found NO new architecture in its recommended path; the coordinator decides.

## 10. Not found, not assumed

The receiver's if1/if2 descriptors; the 0738:2217 descriptor; the make and model of any pad other than the Competition Pro; why the Competition Pro switches identity; a primary source for the hat's origin and for an analogue dead zone; whether any of his pads stalls or drops at the descriptor request;
whether XInput is wanted (asked); whether the Pico's single `g_pad_map` defect (1.3) has ever bitten (never observed: nobody plugged a receiver and a pad together on the Pico).
