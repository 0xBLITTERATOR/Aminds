# R0578 Gate 0 research - R-USB-TWOPLAYER: two USB joysticks as two players on the Amiga's two controller ports

Date 2026-12-03. Model in force: Sonnet 5.5 (claude-sonnet-5-5); no subagent, no deviation (the model decision is `dependency_and_options.md` section 5).
Branch `r0578-gate0` from `main` 5af848a1 (R0577 FROZEN 2026-12-02). Nothing in `src/` changes at Gate 0; nothing was run on the board; no board result is claimed.
No build, no verify, no probe was run: every statement below is a reading of a file at the cited line, or of the AHRM node cited.

Grades: [REPO f:l] this repository at 5af848a1; [AHRM nodeNNNN] the Amiga Hardware Reference Manual as cached at /home/francesco/ahrm_adcd21/txt (the Authorized Technical Ground Truth,
Manifest 4.3.1); [OBS] an observation on record (a board log of his); [INF] inference of this record, never used to decide; [CONV] a convention the project owns (Manifest 7.2);
[HIS] his words, recorded. Circle, Linux, U-Boot, WinUAE, vAmiga: NOT consulted (this release has no controller, PCIe, chipset-timing or USB-wire subject of theirs: the subject is
which Amiga port a state word goes to, and the project's own wire).

## 0. What the release is, and where it comes from

0.1 The register row: R-USB-TWOPLAYER "two USB joysticks as two players: the first on the Amiga's second port, the second on the first port (the mouse's) when no mouse is attached.
The Pi-Pico packet protocol carries one joystick state (one SW_STATE word, ADR-0034): two players change that shared format, new architecture"; "a release of its own, after R0576"
[REPO NATIVE_USB_INPUT_MILESTONE_STATE.md:96].
0.2 Its origin: R0576 Gate 0, Domanda 3. His first-round words were a question: "Con la A, se collego due joystick su due porte del Pi 4 funzionano come giocatore 1 e 2?"; the
reply was no; re-asked, his answer "a: un giocatore ora, due giocatori in una release dopo (Recommended)" [HIS, REPO releases/R0576_USB_Other_Pads/docs/gate0/risposte.md:14-21].
So the expectation he first held is exactly this release's behaviour: two pads on two Pi sockets are player 1 and player 2.
0.3 His opening words, 2026-12-03: "Ok" to the proposal "Poi: il gioco a due (R-USB-TWOPLAYER) ... Sono due joystick USB come due giocatori. Il secondo va sulla porta del mouse
quando il mouse non e' collegato." [HIS, as given in the coordinator's brief of this release]. They fix the intent: the second pad on the mouse's port WHEN the mouse is absent. They do not say
what happens in the other cases (mouse present; a pad added or removed while playing; more than two pads; the Pico image): those are the questions of `domanda.txt`.
0.4 What is shipped today (the starting point, R0577 FROZEN 2026-12-02): the image `kernel8-r0577-shipped.img` reads the keyboard, mouse and joysticks on the Pi's own USB on core 3
[REPO CLAUDE.md, item 1]. Every standard USB HID joystick drives the Amiga's SECOND port; several pads are summed (bitwise OR of their six-bit words) into one word and one device
[REPO docs/adr/0093-native-usb-keyboard.md A2.1 item 2, A2.2 (lines 807-811); src/hal/rpi4/usb_ptr.c:121-152 (`usbh_pad_publish`)]. The mouse is on the FIRST port.

## 1. The Amiga side (ground truth), and what it fixes

1.1 Two identical connectors. "Each Amiga has two nine-pin connectors that can be used for input or output with a variety of controllers", pin table 8-1: pins 1-4 are the joystick's
Forward/Back/Left/Right (the mouse's V/H/VQ/HQ pulses), pin 6 button 1, pin 9 button 2 (the second button, optional) [AHRM node017D]. "J11 is the right controller port connector
(JOY1DAT, POT1DAT). J12 is the left controller port connector (JOY0DAT, POT0DAT)" [AHRM node0109]. Nothing in the manual makes one port the joystick's and the other the mouse's; the
register list names JOY0DAT "port 1" and JOY1DAT "port 2" [AHRM node017E] (the project's own numbering is port 0 = JOY0DAT = left, port 1 = JOY1DAT = right, and says so:
[REPO include/aminds/am_pointing_model.h:60-76]).
1.2 A digital joystick is read from the same registers as a mouse. "the data registers for the joysticks are the same as the counters that are used for the mouse or trackball
controllers. The joystick registers are named JOY0DAT and JOY1DAT"; Table 8-3: right = bit 1, left = bit 9, back = bit 1 XOR bit 0, forward = bit 9 XOR bit 8 [AHRM node0183];
"The JOY[0/1]DAT registers are always valid and may be read at any time" [AHRM node010B]. So a pad on the first port is read by the guest from JOY0DAT with the same decode; the
hardware does not distinguish. [INF] On a real Amiga a guest that treats port 0 as the mouse (Intuition's input device) would read a pad's directions there as pointer motion: the manual says the
counters are shared, it does not describe any program. This is a consequence he will see in Workbench with a pad on the first port; it is his own request's consequence, not a defect.
1.3 The fire buttons. "The fire buttons for ports 0 and 1 are connected to bits 6 and 7 of CIAAPRA ($BFE001). A 0 here indicates the switch is closed" [AHRM node0183]; the CIA-A PRA
row reads `/FIR1 /FIR0 /RDY /TK0 /WPRO /CHNG /LED OVL` from bit 7 down [AHRM node012E]; "Port 1 uses bit 6 and port 2 uses bit 7" [AHRM node0182] in the manual's own numbering.
node010C contradicts itself (its prose gives PRA bit 7 = left, bit 6 = right; its own figure shows ports 0 and 1) [AHRM node010C lines 18-21, 50-56]; the project settled it at R0471 Gate 0
against five witnesses: PA6 is the first (left, mouse) port, PA7 the second [REPO src/machine/am_pointing_model.c:226-231, 232-244]. Nothing new is decided here.
1.4 The second button is pin 9, "one of the proportional pins", read through POTGOR/POT0DAT/POT1DAT (pot pin index = port x 2 + 1) [AHRM node0182, node018B (POTGO bits 14 and 10: "data for
port 2, pin 9" and "data for port 1, pin 9 (right mouse button)")]; the project's model already presents it for both ports (the mouse's right button on the first, the joystick's second
button on the second) [REPO am_pointing_model.c:190-224]. Pin 5 of the first port is the mouse's middle button [AHRM node017D; REPO am_pointing_model.c:201-203]; a pad has no use for it.
1.5 What the Amiga side therefore needs: for each port, the pins a pad closes (four directions, fire, button 2) presented exactly as a joystick on that port: the model's existing
`present_switch`, `present_pots`, `present_fire` do it for ONE port (`sw_port`). Nothing in the chipset (am_chipset_joy_pins, _pot_pins, _fire_pins, [REPO include/aminds/am_chipset.h:4020-4062]) is port-specific
in its meaning; `am_chipset_joy_pins` takes the port as an argument [REPO am_pointing_model.c:164, 109].

### 1.6 The AHRM sweep (checklist A-i, A-ii, A-iv-bis)
Corpus /home/francesco/ahrm_adcd21, 748 files (`ls | wc -l`), searched with `LC_ALL=C /bin/grep -a -l -E` on txt/node*.txt, the node LISTS made by the bare pattern; every returned node has a disposition.
Patterns and returned nodes:
- `JOY0DAT` and `JOY1DAT` (the same 12 nodes): 0011 (register summary A-Z: index only; consulted, irrelevant: no port policy), 0038 (JOY0DAT/JOY1DAT register description: used via node0180/0183),
  0060 (summary by address: irrelevant), 0109 (used 1.1), 010A (mouse/trackball: consulted, irrelevant to a pad), 017E (used 1.1), 0180 (counters: consulted, irrelevant: mouse), 0183 (used 1.2, 1.3),
  01AC (hw_examples.i include file: names only, irrelevant), 023F (list of tables: irrelevant), 026B and 026F (index pages: consulted, irrelevant; 026F points at "with joystick, 232").
- `FIR0|FIR1` (1 node): 012E (used 1.3).
- `POTGO` (12): 0011, 003B (POTGO/POTGOR register: used 1.4 via node018B), 0060, 010D (proportional controllers: irrelevant), 017E, 0186 (interpreting position: irrelevant), 0187 (proportional registers:
  irrelevant), 018B (used 1.4), 01AC, 023F, 0278 and 027D (indexes: irrelevant).
- `POT0DAT|POT1DAT` (11): 0011, 003A (register: consulted, no port policy), 0060, 00AC and 00AD (ECS: out of Roadmap scope, irrelevant), 0109, 010D, 017E, 0187, 01AC, 0278.
- `POTINP` (9): 003B, 0060, 010D, 010E (light pen: irrelevant), 018B, 01AC, 023F, 0278, 027D: the old name of POTGOR; no port policy.
- `controller port|Controller Port` (16): 0001 (preface), 0006 (peripherals), 0109, 010C (used 1.3, noted contradiction), 017C (chapter intro: "Two multiple purpose mouse/joystick/light pen control ports", used 1.1),
  017D (used 1.1), 017E, 017F (mouse counters: irrelevant), 0182 (used 1.3, 1.4), 0183, 0184 (proportional: irrelevant), 0189 (light pen: irrelevant), 018B, 0253, 025B ("Controller Port ... joystick, 232",
  index), 0266 (indexes).
Not found: any text assigning a device to a port ("mouse in port 1") or describing a program's reading of port 0; the project's convention note already records that ([REPO am_pointing_model.h:60-76],
"The AHRM nowhere states which port a mouse belongs in"). What the sources DO state adjacent to that silence: the two connectors have identical pin assignments (node017D) and the joystick decode is the
same for both registers (node0183, node010B). No ROM Kernel Reference Manual is in the local corpus (same header note). Nodes read in full: 017C, 017D, 017E, 0182, 0183, 0184, 0109, 010B, 018B; the rest by their
first lines and the matching lines. No node returned is left "not read" on an on-topic claim.

### 1.7 Addendum at Gate 2 revision 2 (2026-12-03): the two sweeps and the figures that 1.6 left without a disposition (Gate 2 round 1, finding 14; checklist A-i, A-ii, A-iv-quater)
Added, not rewritten: 1.6 stands as it was. Corpus and method as 1.6: `cd /home/francesco/ahrm_adcd21/txt; LC_ALL=C /bin/grep -a -l -E 'CIAAPRA|BFE001' *` and `LC_ALL=C /bin/grep -a -l -i 'fire button' *` (the fire buttons' register is CIAAPRA / $BFE001 in the decisive passages, node0183:51, node0182:20-21,
which the 1.6 patterns, taken from the joystick registers' names, did not return by that name). Each node's matching lines were read.
`CIAAPRA|BFE001` returns 12 nodes:
  00EE (the power LED, CIA A $BFE001 bit 1: irrelevant to the fire buttons), 010C (used 1.3: the fire buttons, PRA0 bit 7 = left controller port, with its noted self-contradiction), 012E (used 1.3: the register map row "/FIR1 /FIR0 /RDY /TK0 /WPRO /CHNG /LED OVL"),
  017E (used 1.1: "Input and output for pin 6 (port 1 & 2 fire buttons)"), 0182 (used 1.3, 1.4), 0183 (used 1.3), 018B (used 1.4), 018D, 018E, 018F (the disk subsystem's use of CIAAPRA bits: sensing bits /RDY /TK0 /WPRO /CHNG, not bits 6 and 7: irrelevant),
  0253 and 0254 (indexes C and CIAAPRA: page numbers into the disk and CIA chapters: irrelevant).
`fire button` (-i) returns 13 nodes:
  0109 (used 1.1), 010A (the mouse/trackball page: "LBUT* Left mouse button, see Fire Button": the mouse's pin 6 is the same pin; consulted, no port policy), 010B (used 1.2: "always valid"), 010C (used 1.3), 017E (used 1.1), 0183 (used 1.3), 018B (used 1.4),
  0184 (proportional controllers: a diagram's label: irrelevant), 0185 (paddle fire buttons are the direction lines: irrelevant to a digital joystick), 025F (index D: "Digital Joystick - connection, 329, fire buttons, 329": a page number: irrelevant),
  01AD (the list of figures: names Figure E-1 only: see the figures below),
  0117 (NEW WITNESS, Appendix E: "Port Signal Assignments for 8520 CIAS": "PA7..game port 1, pin 6 (fire button*)", "PA6..game port 0, pin 6 (fire button*)", node0117:20-21),
  014A (NEW WITNESS, Appendix F: the same two lines, node014A:34-35).
The two new witnesses AGREE with the convention R0471 settled (PA6 = port 0, PA7 = port 1; project note am_pointing_model.c:226-231, and R0471's five witnesses): they are a sixth and a seventh witness for it, not a change. No decision of this release moves. [Gate 2 round 1, finding 14: "No decision changes".]
The figures linked from nodes marked USED, with the disposition each had no entry for: Figure 8-1 (Controller Plug and Computer Connector, linked from node017D:22-26): an image not in the text corpus; its content, the pin numbers 1-4, 6, 9 and their functions, is stated in the text of node017D that 1.1 uses; no claim of this release rests on the picture alone.
Figure 8-3 (Joystick to Counter Connections, node0183:58): the joystick's connection to the counters; decoded at R0418/ADR-0033 D3 (cited in releases/R0471_Mouse_Delivery_Path/docs/gate2_review_a1_attempt4.md:223), and 1.2's Table 8-3 reading rests on node0183's text, not on the picture. Figure E-1 (Reading Fire Buttons, node01AD:98 and node010C): read from the unflattened HTML at R0471
(releases/R0471_Mouse_Delivery_Path/docs/research_gate0.md:110) and resolved there on five witnesses; this release adds nothing to it.

## 2. What the machine does today with the switch device (REPO, at 5af848a1)

2.1 The wire has ONE switch device. `AM_PKT_SW_STATE = 0x08`, ARG bits 0-5 = forward, back, left, right, button 1, button 2, "bits 6-7 reserved"; `AM_PKT_DEV_STATUS = 0x09`, ARG bit0 attached, bit1 0 =
pointing / 1 = switch, "bits 2-7 reserved", "Reserved bits are IGNORED on receipt" [REPO docs/adr/packet_contract_rp2040_pi.md:40; include/aminds/am_packet.h:30-35, 46-50]. The frame is 5 bytes, one SEQ stream
for every type, `am_pkt_valid` accepts types `0x01..0x0A` [REPO am_packet.h:40, 71-76]. DEV_STATUS bit 2 is already used: `0x06` "switch, refused" [REPO usb_ptr.c:26-27, 163; packet contract line 83].
2.2 The consumer: the bridge turns SW_STATE into `AM_PTR_EV_SW(arg)` and DEV_STATUS into `AM_PTR_EV_DEV_STATUS(arg)` [REPO src/hal/am_input_bridge.c:142-153]; a SEQ gap clears BTN and SW
(`clear_pointing`, :53-57, :99). The sink passes events through the F12 menu's filter into the input port's queue (the HAL-side model entry, ADR-0068) [REPO src/hal/rpi4/kbd_input.c:121-128; src/hal/am_input_port.c:137-157].
2.3 The pointing model owns BOTH ports and all four pot pins in one object (a design constraint: `am_chipset_pot_pins` writes the whole register in one store) [REPO am_pointing_model.h:14-18;
am_pointing_model.c:190-208]. It has exactly one `sw` word and one `btn` word, `ptr_port = 0` and `sw_port = 1` bound at init [REPO am_pointing_model.h:60-76, 99-110; src/hal/rpi4/main.c:2804-2807];
`AM_PTR_EV_SW` sets `sw = arg & 0x3F`; `AM_PTR_EV_DEV_STATUS` with bit 1 clear sets `ptr_present`, with bit 1 set `sw_present`, and a detach clears that class's state (`btn`, `pend`; or `sw`) [REPO am_pointing_model.c:301-328].
"The attached flag GATES NOTHING (A1.2(13)): the model presents whatever the device reports" [REPO am_pointing_model.c:305-311].
2.4 What the model presents each field, in order: `expand_motion` (the pointing device's quadrature steps on `ptr_port`, and, when no motion is pending, an IDLE RE-PRESENTATION of the phase it just read
so the pointing port's pins are asserted every field: "A1.2(9) requires the full pin state of BOTH ports on every field tick") [REPO am_pointing_model.c:88-141, 116-140]; `present_switch` (the four direction pins of
`sw_port`) [:149-169]; `present_pots` (all four pot pins in one store; right/middle mouse buttons on `ptr_port`, the switch's button 2 on `sw_port`) [:190-224]; `present_fire` (PA6 + port number for the pointing device's
left button, PA7 for the switch's button 1: `1 << (6 + port)`) [:232-244]. It runs once per field, last in the field hook, atomically with respect to the guest [REPO am_pointing_model.h:140-153; am_pointing_model.c:336-347].
2.5 CONSEQUENCE (the first design fact of this release) [INF from 2.3-2.4]: a joystick on the FIRST port cannot be had by "sending the state to the other port". `present_switch`, `present_pots` and `present_fire` take
their port from `sw_port` (one value for the whole object), while `expand_motion`'s idle re-presentation re-asserts the first port's pins from the counters' own phase every field: a switch word presented on port 0 would
be overwritten by the idle re-presentation (the later `present_switch` call is on port `sw_port`, not port 0). The model therefore needs, for the first port, an OWNER (a pointing device or a switch device) and the matching
presentation; this is a change to the model's state and to its field hook, not a wire-only change.
2.6 The hash. `am_pointing_model_hash` folds every member BY NAME into the barrier's model hash, group 7 [REPO am_pointing_model.c:378-388; docs/adr/0069 D5 (lines 178, 195-217)]; `tests/check_hash_coverage.sh` fails if a
member of `am_pointing_model_t` is neither hashed nor listed in the exclusions table with a reason [REPO tests/check_hash_coverage.sh:1-30]. A new member is therefore hashed on EVERY image that links the model (the host
exporter, the board images) unless the fold is conditional; this is the blast radius to be dispositioned at Gate 1 (it is the same class of finding as "the default images byte-identical" of ADR-0086 D8 and R0574-R0577).
2.7 The F12 menu keeps its own copy of the last wire words: `btn_wire` and `sw_wire` (one each), cleared by a DEV_STATUS detach of that class, set by each BTN / SW event, replayed when the menu closes; while the menu is
open SW and BTN are dropped from the guest [REPO src/hal/rpi4/am_disk_menu.c:274-300, 80-106; am_disk_menu.h:149-150]. A second switch word needs a second `sw_wire`; otherwise the second player's held direction would be lost or
stranded across the menu.
2.8 The input port's recovery: `dev_pending[2]` remembers a refused DEV_STATUS per device, indexed by ARG bit 1 (pointing / switch); the recovery sequence (BTN 0, SW 0, then the pending DEV_STATUS) is fixed [REPO include/aminds/am_input_port.h:114;
src/hal/am_input_port.c:137-157, 260-300]. A second switch device is a third index.
2.9 The input record (the Oracle's and the exporter's view of the events): one kind, `AM_INREC_JOY = 5`, with `a` = the pointing kind and `b` = the argument byte [REPO include/aminds/am_input_record.h:45-56]; the kind codes
are numerically the exporter's (`rx_event_kind_t`), pinned by `_Static_assert`s in `tools/refexport/refexport.c` [REPO am_input_record.h:18-23]. A second player carried as an existing kind with a changed ARG leaves the codes
alone; carried as a new kind it adds a code to the exporter's enumeration, the [BI] formatter and the comparison tool [INF, to be read at Gate 1].
2.10 No joystick emulation by the keyboard exists: `joystick` occurs in no keymap or keyboard source (`grep -rIl -i joystick src include` lists only the pad, the mouse model, the USB glue and the selection units), and no
ADR text proposes it. Nothing to preserve or exclude.

## 3. What the USB side does today (core 3, REPO)

3.1 One switch device, N pad slots. `usbh_ptr_t` holds a pool `ps[AM_HID_MOUNT_SLOTS = 8]` of per-pad slots (map, last word, used), the pad tracker `pmnt`, the combined word `pd_comb`, the last published `pd_sent`, the deferral flag `pd_dirty`
[REPO src/hal/rpi4/usb_host.h:471-499; src/hal/usbhid/am_hid_mount.h:32]. `usbh_pad_publish` ORs every used slot's word and publishes one SW_STATE if it differs from the last one sent and 5 bytes are free, else sets `pd_dirty`
[REPO usb_ptr.c:121-152]. The tracker's none-to-one transition sends DEV_STATUS 0x03, one-to-none 0x02 [REPO usb_ptr.c:182-191; ADR-0093 A2.1 item 2].
3.2 The unit of a pad is the INTERFACE (the pipe and its slot, `pm`), not the device: R0576 gives every class 3/0/0 interface that passes the classifier its own slot, and a device with two such interfaces would hold two
[REPO usb_ptr.c:85-108, 154-200; usb_host.h:373; releases/R0576_USB_Other_Pads/docs/gate0_research.md 2.3, 7.5]. Two players are per DEVICE, so "which device is this slot" is information the glue must carry (the
worker slot `ws` is in hand where the pipe is: `usbh_pad_mount(p, ws, pi)`) [REPO usb_ptr.c:155, 182]. The record does not show a real pad with two accepted interfaces; the Competition Pro has one [OBS r0576_s4_f.log lines 223-224:
`hid slot=3 if=0 rd=named`, `dev ... vid=0x0079 pid=0x181c`].
3.3 The mouse is a second tracker `mmnt` (one mouse converter, one `P.mouse`); "no mouse attached" on core 3 is `am_hid_mount_count(&P.mmnt) == 0` [REPO usb_ptr.c:381-392, 716; usb_host.h:471-473]. The mouse's presence is
also on the wire, as DEV_STATUS pointing attached sent at the first mount and once a second while mounted, detached at the last unmount [REPO usb_ptr.c:385-390, 741-749; ADR-0093 A1.5 in packet_contract_rp2040_pi.md:83].
3.4 The K range: core 3's USB code has "no static storage (K4: every datum is in usbh_state.ptr)", one callback address, and a closed call list [REPO usb_ptr.c:6-9]. New per-player state (an assignment table, a second
combined word, a second "last sent") goes in `usbh_state.ptr`, counted in its size, and the new decisions must stay inside the K list.
3.5 Enumeration order, which decides "player 1" at a cold boot: at boot the devices were enumerated in hub-port order (mouse route 0x00001, receiver 0x00003, Competition Pro 0x00004), and after a replug the
Competition Pro came back on route 0x00002 [OBS logs/r0576_s4_f.log lines 189, 216, 224 (first enumeration) and 611 (re-enumeration)]. So "the order the pads were plugged" is, at power-up, the hub's port order; after power-up, the order of the
plug events. The two are not the same thing and the user cannot see the first: this is a real question (Domanda 2).
*(2026-12-03, the fresh question check `question_check_fresh.txt` FAIL 3: the latest log, `logs/r0577_s3_h.log`, enumerates mouse 0x1, Competition Pro 0x2, receiver 0x3; R0576's S4 log and R0577's `r0577_s3_f`/`_f2` have the Competition Pro on 0x4 after the receiver. The receiver is not a joystick: both its interfaces read `notjoy` (R0576 S4), so it never takes a player slot. Fixed, not worked around.)*
3.6 Two pads of ONE model. The Competition Pro is a named device (VID:PID 0x0079:0x181c) whose report descriptor is never requested (the "rd=named" rule, HP2: it dropped off the bus at its descriptor request in S2b); the
named device takes a slot from a template map [REPO usb_ptr.c:160-181; R0574 spec MJ-7.2, MJ-7.12, per releases/R0576_USB_Other_Pads/docs/gate0_research.md 2.2]. Two pads with the same VID:PID would both take the named path; whether the
hub and the glue treat two identical devices without confusion (the identity changes seen with one: 0738:2217 and back) has not been observed. [OBS: only one Competition Pro has ever been connected: R0576 D1 b, his "non ho altri pad adesso"
(risposte.md:7-8).] Not assumed; a sitting question (Domanda 5).

## 4. The RP2040 / Pico path

4.1 The firmware holds ONE pad map `g_pad_map` and ONE pad tracker, walks the descriptor straight into the live map, and emits SW_STATE / DEV_STATUS from the single word [REPO firmware/rp2040/src/main.c:65, 319-358, 396-409].
It does not sum several pads (R0576's OR is the Pi path's) and has the defect R0576 found in its walk (a later non-pad interface can overwrite the live map; R0576 research 1.3, not fixed on the Pico because it is not reflashed).
4.2 "The RP2040 is never reflashed in this milestone" [REPO NATIVE_USB_INPUT_MILESTONE_STATE.md:60]; flashing it is a step on HIS hardware [REPO docs/adr/0086 line 357]. The RP2040 image is `kernel8-r0575-shipped.img` (the rollback).
4.3 The wire is a CONTRACT shared by the firmware and the Pi's decoder (`am_packet.h` is compiled by both, "shared VERBATIM") [REPO am_packet.h:4-9]. In the native USB image producer and consumer are one image and the
frame never leaves the chip ("in an image built with AMINDS_USB_KBD there is no firmware: producer and consumer are one image", ADR-0086 A4.2) [REPO docs/adr/0086 line 116], so the contract's FORM matters there only because the
consumer's code (bridge, port, model, menu) is shared with the Pico image. Therefore: changing the frame for the native image changes the shared consumer; a Pico image built from the same consumer is affected even if its firmware is not.
4.4 The compatibility rule for any new type or new ARG on this wire is already written (ADR-0086 D1.2 and Context 6): on an image whose valid types are 0x01..V, a frame of type T and ARG A must satisfy A not in 0x01..V,
((T xor A) + 1) mod 256 not in 0x01..V, T != 0xA1, and the old-bridge probe must be re-run (T-OLD); "each of 0x01..0x0F makes today's bridge deliver a phantom event" for a new type `0x0A` [REPO docs/adr/0086 lines 54-56, 102, 326].
Applied to a candidate design, not decided here (the wire's form is Gate 1's): (i) a new type `0x0B` fails `am_pkt_valid` on every old consumer (bad frame, resync, release-all at the next packet); (ii) a player bit in SW_STATE's
reserved bit 6 is read by an old consumer as `arg & 0x3F` into the ONLY switch word, so player 2's state would overwrite player 1's [REPO am_pointing_model.c:302]; (iii) DEV_STATUS bit 2 is taken (0x06) and bits 3-7 are reserved
and ignored. Each is a mismatch only when a new producer meets an old consumer (a new firmware with an old Pi image, which the ADR-0086 rule makes safe for one frame type and the project accepted for HOST). Every option is a CONTRACT amendment
(ADR-0034 plus the contract file), ratified by him before code (Manifest 6.3).

## 5. The cases the release must answer (each with what the sources fix and what they leave to him)

5.1 Which pad is player 1. Fixed: today every pad is on the second port, so the lone pad is "player 1" and must remain so (the shipped behaviour with one pad, and with one pad plus any number of others summed in R0576,
must not regress without his word: ADR-0093 A2.2). Open: the rule when two or more are connected: plug order, hub-port order, or the identity of the device (3.5). Domanda 2.
5.2 A pad is unplugged while two are playing. Fixed: a detach must clear that pad's state so a held direction cannot strand (the model's own rule for the mouse and the switch: [REPO am_pointing_model.c:312-326]; R0576's slot free
clears the word, usb_ptr.c:101-108). Open: does the other pad keep its port or move to the second port. A real choice with a cost either way (Domanda 2).
5.3 The mouse. Fixed by his words: second pad on the first port WHEN the mouse is not connected. Open: (a) the mouse is plugged in while player 2 is on the first port; (b) a pad arrives while the mouse is attached; (c) the
mouse is attached at boot together with two pads. Also fixed: only one device can own a port's pins at a time (2.5), so the first port is either the mouse's or the second player's, never both [AHRM node0183: one counter pair per port]. Domanda 3.
5.4 More than two pads. R0576 allows up to eight summed pads (3.1). Open: where the third and later go. Domanda 4.
5.5 Keyboard emulation of a joystick: absent (2.10); no case.
5.6 The F12 menu. Fixed: while it is open the guest receives no mouse button and no switch word; the menu remembers the last words and replays them at close (2.7). Two players need the same treatment for the second word (a
design item, not a question).
5.7 Rule L (core 0 nothing per line; the criterion `lead_min_us >= -5,000` in every window, throttled 0, as R0576 OP-10.5 and R0574 MJ-11.2): the new core-0 cost is the model's field hook (once per field, 2.4) and the drain
of one more kind of frame; the first is a few more instructions in a function already run per field, the second is as many frames as pads change state (a few a second, R0576 research 6.4). R0578 owes its own rule-L reading on its own
image and on the board (the amenders' obligation) [INF]; the check is `check_cck_structure.sh --verify` with its strict comparison, expected SAME if no core-0 per-line code changes.
5.8 Scanline determinism and what the Oracle sees. The guest sees only the controller-port registers (JOY0DAT, JOY1DAT, POT0DAT/POT1DAT, POTGOR, CIA-A PRA) [AHRM node017E]; the Perceptual Oracle compares the guest's output against
the Frozen Reference on the three acceptance titles (Manifest 17.8, CLAUDE.md) and those runs carry no second pad. The obligation is therefore NEGATIVE and testable: with no second pad the new code must change nothing the guest or the barrier
can see (T-ID in the R0574-R0577 sense: the images with the option off byte-identical; the guest-visible state with the option on and one pad identical to R0577's). The model hash is the exception to "nothing changes" unless
the fold is conditional (2.6) and is a Gate 1 disposition. Determinism of the arbitration itself: a decision "which pad is player 2" taken from host events (USB arrival) is as non-deterministic across runs as any live input; it enters the machine
only as ordered events at the field boundary (ADR-0034 D2, ADR-0068), and the input record already captures the events the model receives (2.9). For replay to reproduce a session, the decision must be a pure function of the recorded events: true if
the wire carries the RESULT (a player number in the events), not true if the model decided from a state the record does not hold (INF; this is a reason the arbitration belongs on core 3 with the wire carrying the player, to be decided at Gate 1).
5.9 Two cases the sources cannot settle and which are not asked: the first-port pad's second button and the mouse's right button share POT pin 9 of the same port (1.4): with the mouse absent, no conflict (5.3 rule).

## 6. Not found, not assumed
- No source describes how a real Amiga game or Workbench treats a joystick on the first port beyond the register sharing (1.2); not claimed.
- Whether two identical pads enumerate and behave on the hub (3.6): not observed.
- Whether a real two-player title in the project's acceptance material reads port 0 as a joystick: not looked up (no title is in the acceptance set that needs it; his plan names video games after Spooky Town, MEMORY.md "Plan after Spooky Town"; not a source for behaviour).
- The size of the pool/state addition on core 3 and any CMake or hash-coverage consequence: Gate 1 declares the exact regions.
