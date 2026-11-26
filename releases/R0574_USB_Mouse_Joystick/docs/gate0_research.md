R0574 - NATIVE USB INPUT, P5: THE MOUSE AND THE JOYSTICK ON THE PI'S OWN USB - GATE 0 RESEARCH RECORD
=====================================================================================================

Date: 2026-11-26. Branch r0574-gate0, from origin/main c9c4d50d. P4 (R0573) is read from origin/r0573-gate0 (RATIFIED 2026-11-26, Gate 3 not started).
Model in force: Sonnet 5.5 (claude-sonnet-5-5). No subagent ran; every reading below was made by this session. No deviation to record.
Standing: Gate 0 of a release. Research and dependency analysis only. No src/ change. Nothing built, no test, no verify (the timing lock may be held). Nothing on the board.
Non-normative where it disagrees with the Manifest, the Roadmap, a ratified ADR or the state file (Manifest 11.1).

Files (releases/R0574_USB_Mouse_Joystick/): docs/gate0_research.md (this record, cited "R0574 G0 n.m"); docs/gate0/domande.md (questions for Francesco, Italian);
  docs/gate0/sources_r0574.md (sources, pins, what each carries); R0574_USB_Mouse_Joystick.md (the Release Document draft). The coordinator renames .txt to .md.

Grades (as R0568 and R0573): [PRIMARY] HID 1.11, HUT 1.7, xHCI 1.2c, USB 2.0 (ADR-0088 S1), read at the cited page; [AHRM] the Amiga Hardware Reference Manual, 3rd edition (Manifest 4.3.1),
  ADCD 2.1 HTML cache, read at the cited node; [REPO] this repository (file:line at c9c4d50d unless said); [OBS] a board or PC observation already on record; [INF] this record's inference;
  [HYP] a hypothesis to be read on the board; [CONV] a convention proposed, with its reason (Manifest 7.2); [EXT] hypothesis-grade outside source (ADR-0088 S2's class), used only to describe what
  the RP2040 path does or to state a hypothesis, never to decide. Circle, Linux, U-Boot, WinUAE, vAmiga, Emu68: NOT CONSULTED (no subject of theirs: P5 has no PCIe, VL805, tag or chipset subject).
  One WebFetch of a public VID:PID list (usb.ids) was attempted for the identity 0738:2217 and returned HTTP 404; nothing was read, nothing rests on it.


0. WHAT P5 IS, THE PREMISES, A CORRECTION OF THE BRIEF
------------------------------------------------------

0.1 The row. Roadmap v2.4 section 9B, P5 (his D1 a at P4's Gate 0, "a: solo tastiera (Recommended)"): the mouse and the joystick on the Pi's own USB, a release of its own. The milestone's
  objective: "the guest receives the same events, in the same order and through the same boundary, as it does from the RP2040 today (A2, A6)". N4 a: the acceptance requires the joystick too.
  His decisions that bind P5, none reopened: Q2 a (variant D: the Pi decodes HID on core 3, same event stream over an in-memory link); Q5 a (one source per image, chosen at build time); Q6 a (the same
  devices as today); Q7 a (core 3, polled); Q10 a / state file ("Sonnet for P4-P6 unless their own Gate 0 finds new architecture or state"); "Default images byte-identical until P6" (U8);
  "ridurre al minimo e all'essenziale i run sulla board". Question D1 a of R0573 sends the mouse, the DEV_STATUS keep-alive, the 8 ms sample, the joystick, the report-descriptor walk and the
  Competition Pro's two identities to this release (R0573 KB-1.2; ADR-0093 draft, Out of scope; ADR-0034 A2.4 row "A1.2 (13) and (16)", annotated there as "P5's").

0.2 CORRECTION OF THE BRIEF'S PREMISE (A-v, so no one inherits it). The brief said "the wireless receiver's mouse interface delivered 802 reports". The record says otherwise
  [OBS releases/R0568_USB_Enumeration/docs/gate4/s2b_record.md, "What passed" and s2b_usbh_records.txt #50, #61]: the 802 reports are the WIRED MOUSE 046d:c05a (low speed, hub port 1, slot 1,
  if0 class 3/1/2, ep 0x81 mps 4, bInterval 10); the receiver 3151:4011 (FS, port 3, slot 2) delivered 138 reports on if0 (class 3/1/1, the boot keyboard) and 0 on if1 (class 3/0/0, mps 16,
  rdlen 177) and if2 (class 3/0/0, mps 8, rdlen 20). Nothing on record shows a mouse on the receiver; its if1 and if2 are non-boot interfaces that delivered nothing (they may carry the
  receiver's mouse or consumer-control reports in report protocol; NOT KNOWN, and out of P5's scope as non-boot pointing devices, Q6 a: "the same devices as today" - the RP2040 reads
  boot-protocol mice and report-descriptor joysticks only, firmware/rp2040/src/main.c:318-356).

0.3 What is OWED to P5 by earlier texts (the inventory):
  O1 ADR-0034 A2.4's table [REPO]: the glue duties of A2.2 (3) for pointing and switch devices: DEV_STATUS attached repeated once a second (A1.2 (13)), a pointing sample at least every 8 ms while a
     device is attached (A1.2 (16)); the SEQ stream shared by all three families (one packetizer); R0573 annotated that row as "P5's" (ADR-0093 draft line 371).
  O2 ADR-0090 A3 draft 5's register row R-USB-KBD-RANGE: "the mouse and joystick units join, or a third range ... trigger P5's Gate 1" [R0573 docs/adr_0090_a3_draft.txt:206].
  O3 R0568's freeze record, section 2 and 6 (the two joystick identities go to P5); the state file ledger P3 row; ADR-0090 A2.1 rule 2 (the late drop) and U7 (the Competition Pro's case).
  O4 the Roadmap acceptance: "the mouse moves the pointer and clicks; a joystick moves and fires in a title that reads it" (read at S3 on P6's image; P5 reads the equivalent on its own image).
  O5 R-DM-JOY is CLOSED (R0565 Gate 4 boot 1, Shinobi, his "tutto ok", on the RP2040) and is the "today" against which P5's joystick is judged [REPO SIMD_PATHS state, line 309].


1. GROUND TRUTH, AMIGA SIDE (AHRM): P5 CHANGES NOTHING THERE, AND WHY THAT IS SHOWN, NOT HOPED
----------------------------------------------------------------------------------------------

1.1 The sweep (checklist A-i, A-iv-bis). Corpus: /home/francesco/ahrm_adcd21, 748 files (745 node*.html plus index and two others), ISO-8859 text; searched with LC_ALL=C /bin/grep -a, the node LIST made
  by a bare-pattern grep (-l), contexts printed by separate commands (A-iv-quinquies). Patterns (and counts of nodes): JOY0DAT 12, JOY1DAT 12, JOYTEST 4, POTGO 13, POTGOR 7, POT0DAT 11, POT1DAT 10,
  FIR0 1, FIR1 1, "Table 8-1" 3, quadrature 4, "right mouse button" 2, and the broad union (those, plus "Controller Port", mouse, joystick, trackball, paddle) 55 nodes. Every one of the 55 is
  dispositioned in 1.2 (none "not read" on an on-topic node).

1.2 Dispositions (U used = cited below; C consulted, irrelevant, with the why):
  U node017D  8 / Controller Port Interface: Table 8-1 (pins; joystick: pin 1 Forward, 2 Back, 3 Left, 4 Right, 6 Button 1, 9 Button 2 optional; mouse: pin 1 V, 2 H, 3 VQ, 4 HQ, 5 middle, 6 left, 9 right)
  U node017E  registers used with the controller port (JOY0DAT $DFF00A "port 1", JOY1DAT $DFF00C "port 2", CIAAPRA $BFE001 pin 6, POT0DAT, POT1DAT, POTGO $DFF034, POTGOR $DFF016)
  U node017F  mouse quadrature; "The counters increment when the mouse is moved to the right or 'down' (toward you). ... decrement ... left or 'up' (away from you)"
  U node0180  JOY0DAT/JOY1DAT: bits 15-8 vertical count, 7-0 horizontal count
  U node0181  counters wrap; read at least once per vertical blanking; about 200 count pulses per inch; (its "38 inches per second" figure is the NTSC 1/60 s reading; the project's PAL cap is ADR-0034 A1.2 (9))
  U node0182  mouse buttons: left on CIAAPRA ($BFE001) "Port 1 uses bit 6 and port 2 uses bit 7. 1 = switch open"; button 2 (right) pin 9, a proportional pin; button 3 pin 5
  U node0183  digital joysticks: normally open, closed reads 0; JOYxDAT decode (right = bit 1, left = bit 9, back = bit1 xor bit0, forward = bit9 xor bit8); fire on bits 6 and 7 of CIAAPRA, 0 = closed; a second button "read in the same manner as the right mouse button"
  U node018B  POTGO/POTGOR Table 8-4: DATLY (bit 10) = port 1 pin 9 (right mouse button), DATLX (bit 8) = port 1 pin 5 (middle); buttons read as 0 when pressed; "set both OUT... and DAT... to 1" for the pull-up
  U node0038  JOY0DAT/JOY1DAT register summary (pin-to-counter table; Forward = Y1 xor Y0, Left = Y1, Back = X1 xor X0, Right = X1)
  U node003B  POTGO/POTGOR register summary (bits 15-8 OUT/DAT pairs, bit 0 START)
  U node010A  App. E mouse/trackball: "Up: y decrements; Down: y increments; Right: x increments; Left: x decrements"; connector pin table incl. pin 5 "Unused mouse button", pin 9 "RBUT*"
  U node010B  App. E digital joysticks: "2 buttons max" (node0109); same decode as node0183
  U node010C  App. E fire buttons: its PROSE says "PRA0 bit 7 = Fire* left controller port; bit 6 = right"; this CONTRADICTS node0182/node0183, node012E and its own Figure E-1. The project resolved it at R0471
     on five witnesses (src/machine/am_pointing_model.c:229-230; releases/R0471_Mouse_Delivery_Path/docs/research_gate0.md:94-127): PA6 = port 0 (JOY0DAT), PA7 = port 1. P5 INHERITS that resolution
     unchanged and does not reopen it (B-iv: a recorded outlier stays recorded).
  U node012E  CIAA address map: BFE001 pra bit 7 /FIR1, bit 6 /FIR0 (the register summary the resolution above rests on)
  U node0109  App. E opener: "J11 is the right controller port connector (JOY1DAT, POT1DAT). J12 is the left (JOY0DAT, POT0DAT)"
  C node0039 JOYTEST (a test-write register: no guest software need; not used); node003A POT0DAT/POT1DAT (the proportional counters: the project's model drives pins, not counters; ADR-0033's matter)
  C node0184 node0185 node0186 node0187 node010D (proportional controllers / paddles: no P5 device is proportional; Q6 a)
  C node0189 (light pen); node01AC (hw_examples.i listing); node00AC node00AD (ECS registers: out of scope, Roadmap 12); node00FF (E / Joy Sticks pin list: pins carried by A1.2 (5), consulted, no new claim)
  C node0001 node0003 node0006 node000A node0011 node0060 node017C node01A3 node01AD node01AE node01D6 node01F9 node0207 node020F node023C node023F node0253 node025B node025F node0266 node026B node026F
     node0270 node0272 node0278 node027D node0285 node0286 (front matter, chapter openers, glossary, tables of contents and indexes: they only point at the nodes above; no claim rests on them)
  Figures (A-iv-quater): Figure 8-1 (plug), 8-2 (mouse quadrature, its text part is in node017F), 8-3 (joystick to counter connections), 8-4/8-5 (paddles, charge curves), Figure E-1 (fire buttons; its
     figure was read at R0471). Figure 8-3 was decoded at R0418 and confirmed the model (GATE0_RESEARCH_PROTOCOL.md, A-iv-quater) and Figure E-1 at R0471; this record did NOT re-open any figure
     image and NO CLAIM below rests on a figure not already in those records. Stated, not hidden.

1.3 What P5 changes on the Amiga side: NOTHING. The guest-visible machine is driven by the pointing/switch model (src/machine/am_pointing_model.c, bound at main.c:2792-2795) from the same five
  event kinds (AM_PTR_EV_DX/DY/BTN/SW/DEV_STATUS, include/aminds/am_pointing_model.h:48-59) that the bridge's third sink delivers (kbd_input.c:112-120). The ports are the declared pair
  AM_PTR_PORT 0 (mouse, JOY0DAT, J12) and AM_SW_PORT 1 (joystick, JOY1DAT, J11) (am_pointing_model.h, "The declared port convention"; its owner is Francesco; the AHRM names both ports and fixes neither,
  node0109/node017E). What P5 owes is that core 3 emits THE SAME PACKETS the RP2040 emits for the same HID reports (A2.2 (3)), so this stays true by construction (ADR-0034 D2).
  The mapping of packet bits to pins is ratified (A1.2 (5)) and agrees with the nodes above: PTR_BTN bit0 -> pin 6 (CIAAPRA bit 6 + port), bit1 -> pin 9 (POT Y, node018B DATLY/DATRY), bit2 -> pin 5
  (POT X, DATLX/DATRX); SW_STATE bits 0-3 -> pins 1-4, bit4 -> pin 6, bit5 -> pin 9 (node017D Table 8-1: joystick button 2 on pin 9).

1.4 A cross-check the project had not had (B-i). R0473's header says "No USB HID specification exists in this repository, so the citation is TinyUSB" for the mouse's sign. The primary sources are now at hand:
  HUT 1.7 section 4.2 (PDF p.39): "X: report values should increase as the control's position is moved from left to right. Y: ... from far to near." So HID's +X is right and +Y is toward the user, which
  is exactly node017F's "counters increment when the mouse is moved to the right or down (toward you)". The identity mapping of am_mouse_report (dx -> PTR_DX, dy -> PTR_DY, no inversion) is therefore
  confirmed by two primary sources, not by TinyUSB's struct. The same Y rule gives the joystick's axes: far (forward) is the LOW value, which is what am_pad_report.c:104-120 and :180-190 does
  (low Y -> forward). [PRIMARY HUT 1.7 PDF p.39; AHRM node017F, node010A]

1.5 A finding about a firmware comment, for the record (A-v). firmware/rp2040/src/main.c:324-332 says the mouse "is ALREADY in boot protocol ... so this call confirms a state rather than establishing one".
  HID 1.11 7.2.6 (PDF p.64) says the opposite: "When initialized, all devices default to report protocol. However the host should not make any assumptions about the device's state and should set the
  desired protocol whenever initializing a device." (and F.5, PDF p.85: "By default, the device comes up in non-boot mode"). The RP2040 works because TinyUSB sends the request itself (hid_host.c:536-600 [EXT]).
  P3 (the Pi stack) sends no SET_PROTOCOL at all (ADR-0090 D11, A2.6 (a)): the S2b mouse's 802 reports were therefore received in the device's DEFAULT protocol, which HID 7.2.6 says is report protocol [INF; the log does not record the mouse's report bytes], and counted only (P3 decodes nothing). NOTHING in the sources says a
  report-protocol report of a mouse equals the boot layout (HID 1.11 Appendix B.2, PDF p.71, gives the boot layout: byte 0 bits 0-2 buttons 1-3, byte 1 X, byte 2 Y, bytes 3..n device specific; Appendix G, PDF p.78:
  SET_PROTOCOL "Required" for a Boot Mouse). So P5 must send SET_PROTOCOL(boot) to a class 3/1/2 interface exactly as P4 does to a class 3/1/1 one (R0573 KB-7), and the units' boot-layout assumption
  stands only after that request completes. The cost is one more control request in the enumeration (E18-like), through the TT for the low-speed mouse (the case R0573's HK1 reads for the keyboard).


2. GROUND TRUTH, USB SIDE
-------------------------

2.1 The boot mouse report [PRIMARY HID 1.11 Appendix B.2, PDF p.71]: the boot descriptor is Usage Page (Generic Desktop), Usage (Mouse), Collection (Application), Usage (Pointer), Collection
  (Physical); three 1-bit buttons (Usage Page Buttons, 1..3, Input Data Variable Absolute), 5 constant bits, X and Y 8 bits each, Logical -127..127, Input (Data, Variable, Relative); the table: byte 0
  bit 0 Button 1, bit 1 Button 2, bit 2 Button 3, bits 4-7 device-specific; byte 1 X displacement; byte 2 Y displacement; bytes 3 to n device specific (optional). Hence "len >= 3 is usable" (am_mouse_report.h:
  AM_MOUSE_REPORT_MIN_LEN 3) is a reading of the table, and a wheel at byte 3 is read past (it is "device specific"). What the sources do NOT say: which button is "left" (HUT 1.7 Button page 0x09 (PDF p.110
  in the contents) gives Button 1 as the primary button; the mapping bit0 = left, bit1 = right is the project's and the AHRM's mouse convention (node0182: left on pin 6, right on pin 9) [CONV, as R0473]).
  Resolution: a boot mouse states none (the report carries displacements only); AM_MOUSE_DEFAULT_CPI 1000 is R0473's declared convention (am_mouse_report.h), owner Francesco, unchanged.

2.2 The joystick has no boot protocol [PRIMARY HID 1.11 Appendix B lists B.1 keyboard and B.2 mouse only; the text layer lines 502-513 name the Boot Interface Subclass 1 and the protocols 1 keyboard, 2 mouse]. A joystick or gamepad is class 3 subclass 0 protocol 0 (S2b: "cls=3/0/0" for both identities), so its report layout is whatever its REPORT DESCRIPTOR says. The walk P5 needs is a HID short-item
  parser: item prefix bSize = 0, 1, 2 or 4 bytes with the encoded value 3 meaning 4 [PRIMARY HID 1.11 6.2.2.2, PDF p.36: "0 = 0 bytes, 1 = 1 byte, 2 = 2 bytes, 3 = 4 bytes"], bType Main 0, Global 1, Local 2;
  Input items' Data/Constant, Array/Variable, Absolute/Relative and Null-state bits (6.2.2.5, text layer line 1515-1525: a null-state control "will report a value outside of the specified Logical Minimum and
  Logical Maximum"); Report Size and Report Count give a field's bit length, items "packed on bit boundaries" in descriptor order; "If a Report ID tag was used ... all reports include a single byte ID prefix"
  (8.1, PDF p.65). The project's walk (src/hal/usbhid/am_hid_descriptor.c, R0472) already implements these and cites TinyUSB for them; the primary rows above now back its three load-bearing rules
  (bSize 3 = 4 bytes; the report-ID prefix; the hat's null state as an out-of-range value, which am_pad_report.c:151-166 treats as nothing closed). [PRIMARY; REPO]
  Usages [PRIMARY HUT 1.7 Table 4.1, PDF p.33: Joystick 0x04 CA, Gamepad 0x05 CA; X 0x30, Y 0x31, Z 0x32, Rz 0x35, Hat Switch 0x39 DV; PDF p.40: Hat Switch "a variable value with a NULL state ... four switches
  ... intermediate positions can also be decoded"; Button page 0x09; Simulation Controls page 0x02, Accelerator 0xC4 and Brake 0xC5 (the Competition Pro's two simulation bytes)]. HUT 1.7 does NOT give the
  hat's value-to-direction origin (which value is "up"), and HID 1.11 does not either: the project's "0 is up, increasing clockwise" (am_pad_report.c:52-58, "the layout every hat switch uses") is a [CONV]
  with no primary source. It is inherited unchanged (the units run unchanged, A2.2 (3)) and it is not exercised by the Competition Pro, whose hat never moves (R0472 sitting 1).

2.3 The interrupt-IN path is P3's [REPO usb_enum.c:182-217, usbh_pipe_event; usb_host.h:337-346]: the pipe record already carries cls[3] and the report length; P3 arms the first four HID interfaces of a device
  (USBH_PIPES 4) and decodes nothing. A mouse pipe is cls[1] == 1 && cls[2] == 2; a joystick pipe is a HID pipe with cls[1] == 0 && cls[2] == 0 (the "other" branch of main.c:338-356).
  The report descriptor is requested for every HID interface (E15) into a 2,048-byte control buffer (USBH_BUF_CTL_LEN, usb_host.h:43) and "keeps nothing of it" (R0573 G0 3.2): only its length and a
  32-bit byte sum are logged (usb_enum.c:960-966). 2,048 bytes hold both descriptors in question (49 and 123 bytes).

2.4 Control encoders: SET_PROTOCOL and SET_IDLE are R0573's (class requests, no data stage); P5 needs NO new encoder (SET_REPORT's OUT stage is the LED's; a mouse and a joystick send no output report: the Competition
  Pro declares four LED-page OUTPUT items (R0472's descriptor) that Aminds never writes).


3. WHAT EXISTS TODAY
--------------------

3.1 The RP2040's mouse path [REPO firmware/rp2040/src/main.c]: mount (323-337): SET_PROTOCOL(boot) fire-and-forget, am_hid_mount_add on its own tracker g_mouse_mount, am_mouse_report_init,
  DEV_STATUS attached (ARG 0x01); report (398-399): am_mouse_report_feed -> PTR_BTN (only on change, and on the first report), PTR_DX, PTR_DY (non-zero only; CPI 1000 -> 200 with a residual and a +/-4*127*cpi cap);
  unmount (367-370): am_mouse_report_init, DEV_STATUS 0x00; the two timed duties in the main loop, never in a callback (463-476): the floor, am_mouse_report_floor every 8 ms (the current button word as PTR_BTN,
  no motion) and DEV_STATUS attached every 1,000 ms, both only while a mouse interface is mounted. THE SAME packetizer (g_pk, line 84-95) carries all three families, so there is ONE SEQ stream (A1.2 (7), (12)).
3.2 The joystick path [REPO]: mount (338-356): am_hid_descriptor_walk(desc) -> g_pad_map; accepted: DEV_STATUS attached | SWITCH (0x03), else DEV_STATUS 0x06 (SWITCH | UNSUPPORTED, bit 2, which the Pi ignores:
  R-PAD1); report (400-409): am_pad_report_to_sw, SW_STATE sent only when the 6-bit word CHANGES; unmount (371-374): g_pad_sw = 0, DEV_STATUS 0x02. The joystick has NO floor and NO once-a-second
  repeat on the RP2040 (ptr_service counts only g_mouse_mount: line 465) - the A1.2 (13)/(16) duties are the pointing device's alone today. (Gate 1 must say whether the virtual wire gives the switch device
  them; 6.2.) C-PAD3 (the Competition Pro): am_pad_quirk.c (123-byte descriptor read from Linux on 2026-10-03, R0472 sitting 1), an application class driver (main.c:128-274) that claims ONLY 0079:181c, sends NO
  report-descriptor request, opens the interrupt IN endpoint and walks the stored descriptor at init (main.c:513-514).
3.3 What a Competition Pro 0079:181c sends [REPO, hand-decoded from the 123 bytes in am_pad_quirk.c, this session; stored sum 0x1cb7, length 123 checked]: Gamepad collection; 15 one-bit buttons (usages 1-15,
  bits 0-14) + 1 constant bit; a 4-bit Hat Switch (logical 0-7, physical 0-315, unit degrees, null state) + 4 constant bits; four 8-bit axes X, Y, Z, Rz (0-255); two 8-bit Simulation bytes; 72 input bits = a
  9-byte report (R0472 diag 2: "29 interrupt-IN transfers of 9 bytes each, every one OK" [OBS]); four LED-page output items. The walk therefore finds buttons 1 and 2 at bit offsets 0 and 1, the hat at 16/4, X at 24/8, Y
  at 32/8. Observed on a PC [OBS R0472 sitting 1]: the hat never moves; the stick is digital on X and Y; fire is buttons 0, 1, 3, 4 in the kernel's numbering (not the descriptor's usage order: Linux numbers
  differently; the project's rule is "the first two buttons in descriptor order", C-PAD1). RP2040 acceptance on the board: R0472 sitting 3 (Bubble Bobble, "working very well", J1-J7 pass, 518 packets) and R0565 boot 1
  (Shinobi, his "tutto ok") [OBS]. That is the "today" P5 is judged against.
3.4 The Pi's current guest path [REPO]: kbd_input.c: uart0_getc_nb drained into am_input_bridge_byte (kbd_input_poll, 215-224); the bridge's SEQ-gap rule (release-all and clear_pointing before the packet),
  STATUS rule, four sinks (sink_event, sink_reset, sink_pointing, sink_host, 89-135); sink_pointing -> R0564's menu filter -> am_input_port_push_pointing -> the boundary -> am_pointing_post (am_pointing_model.c),
  presentation once per field (main.c:2781-2795, 3121, 3808). Under AMINDS_USB_HOST today the guest's input stays UART0 (R0568) and the USB host's interrupt reports are COUNTED AND DROPPED (R0573 KB-6.10).
3.5 What R0573 will add [REPO origin/r0573-gate0 specs/usb_keyboard.md rev 5, ADR-0093 draft 5, ADR-0090 A3 draft 5; RATIFIED 2026-11-26, code not written]: the wire (kbw 640 B: wr + 512-byte ring; kbr 128 B;
  kbt 640 B: the two 256-byte tables built by core 0), the K range with rules K1-K9 and one named exception (am_keymap_modifier's 8-byte table), eight usbh_kbd_* entry points, usb_kbd.c, a "kbd" flag on the
  pipe, the arm test (a keyboard pipe armed only when the ring has >= 100 free bytes), groups published whole (stage of 128 bytes), a drain bound of 16 bytes a call, 21 stat words, option AMINDS_USB_KBD (macro
  AM_CORES_USB_KBD) with refusal R0573-1. Every one of these is keyboard-shaped (one mount table, one stage, K1's closed list of six worker functions, the table of callbacks in K8); P5 generalises or parallels them.


4. THE JOYSTICK'S TWO IDENTITIES: WHAT S2b PROVES AND DOES NOT PROVE, AND WHAT DECIDES
-------------------------------------------------------------------------------------

4.1 The record [OBS s2b_usbh_records.txt, with record numbers]:
  #27-#28 t=1003/1015 hub port 4 reset (FS), addr slot 3 (no dev record yet);  #29 t=1259 port change, #30 "hid slot=3 if=0 rd=dropped cc=6", #31 "gone ... reason=detach xfer=0": the device left at its
  report-descriptor request; #32-#33 t=1515/1527 reset and address again; #34 "hid rdlen=49 rdsum=0x000009a8"; #35 "dev vid=0x0738 pid=0x2217 bcd=0x0100 cls=0/0/0 mps0=64 cfg=1 len=41";
  #36 "if cls=3/0/0 ep=0x81 mps=8 bint=8"; #42, #65-#95 its reports: 7,139 at t=60 s, 14,354 at the unplug (~122 a second = one per 8 ms); #43-#46 four cc=36 split errors at the unplug (#47 t=119,293).
  #54-#59 the replug on hub port 2: "hid slot=3 if=0 rd=skip" (the learned list holds 0079:181c), "dev vid=0x0079 pid=0x181c bcd=0x0100 cls=0/0/0 mps0=64 cfg=1 len=41", "if cls=3/0/0 ep=0x81 mps=64 bint=8";
  its reports: 4,845 at t=180 s ... 41,492 at t=480 s (43,447 at 495 s: ~122 a second, no change of identity in 355 s).
4.2 PROVED by the record [OBS/INF as marked]:
  (1) Both identities deliver a continuous stream of interrupt reports at the device's 8 ms interval whether or not the stick moves (122 a second): a joystick path that sent SW_STATE per report would flood
      the wire; the RP2040's "only when the 6-bit word changes" (main.c:404-408) is the right rule and must be kept [INF from #42, #65-#95; R0472 sitting 3 "flat while it rests"].
  (2) The two identities have the same configuration length (41) and the same device descriptor shape (bcd 0x0100, mps0 64, cls 0/0/0, one HID interface 3/0/0, interrupt IN 0x81, bInterval 8) and differ in
      the VID:PID, the report descriptor length (49 against 123) and the endpoint's wMaxPacketSize (8 against 64) [OBS #35-#36, #58-#59; 0079's 123 from R0472 sitting 1]. An interrupt data packet carries at most wMaxPacketSize bytes of payload and
      need not be padded to it [PRIMARY USB 2.0 5.7.3 "Interrupt Transfer Packet Size Constraints", text layer usb_20.txt:2945-2954]. A report is normally one packet, so the 0738:2217 report is probably at most 8 bytes
      and NOT the 9-byte report of 0079:181c [INF, not proved: the sources do not forbid a device splitting a report over packets; the record carries no report length for slot 3's 0738 phase]. What IS certain is that the
      49-byte descriptor is not the stored 123-byte one (the lengths differ), so the layouts differ.
  (3) The 0079:181c identity is the one the device had at the FIRST enumeration [INF, strong]: rule 2's list is built only by drop_add of the dropped device's own d->vid:d->pid (usb_enum.c:573, 1226, 1266),
      and the replug skipped the request, so the list held 0079:181c, so the device that dropped at #30 was 0079:181c. This is why the VID:PID needed no dev record.
  (4) The request is associated with the switch [INF]: four enumerations that made the request ended in the device leaving (S2 boot #35 and S2 replug #48, per the S2b record's pattern section; S2b boot #29;
      R0472 diag 1 on the Pico); four that did not make it stayed on the bus (S2b replug, 355 s; R0472 diag 2; R0472 sitting 3, 215 s of play; R0565 boot 1) [OBS]. One device throughout. The alternative
      "a timer in the device about 256 ms after the reset" is NOT supported: the replug showed no port change 256 ms after its reset (#55 at t=140,287; none until the end). Association, not cause (4.3 (a)).
4.3 NOT PROVED (the gaps, A-v):
  (a) the CAUSE (the request, the sequence of control requests, power, or the device's firmware) - R0472 diag 1 excluded power for the RP2040's port only under its conditions and called H2 "confirmed"
      from one differing variable [OBS R0472 diag 2]; why Linux works is unknown (H2 there was "the host's request sequence", unsourced). [HYP]
  (b) the 0738:2217 report descriptor's CONTENT: the records carry its length (49) and a byte sum (0x9a8) only (usb_enum.c:960-966). It CANNOT be decoded from them. Nothing else in the repository holds it
      (grep for 0738/2217 across *.md *.txt *.c *.h *.py *.sh finds the S2b material only, no descriptor). A PC read would not help unless the PC provokes the switch: R0472 read the device on a PC as 0079:181c
      (123 bytes) [OBS sitting 1].
  (c) whether am_hid_descriptor_walk accepts the 49-byte descriptor (it needs a hat OR an X/Y pair, and at least two buttons: am_hid_descriptor.h) and what its two fire buttons would be.
  (d) whether 0738:2217 is the same product in another mode (his answer "stesso joystick" is the only evidence, and it is physical: one unit, one cable) and whether the mode persists across power cycles
      (it did not: the replug came back as 0079:181c, because no request was made).
  (e) the 0079:181c identity of the FIRST enumeration is inferred (4.2 (3)); no dev record holds it.
4.4 What a Gate 3/4 could do to decide:
  D-A. REMOVE THE FORK: never ask the 0079:181c for its report descriptor, on the first enumeration too. Rule 2's list is learned (S.dropped, usb_host.h:441, RAM, empty at every boot), so every boot's first
       enumeration asks and loses the device for ~270 ms, and the device then returns as an identity the project has no descriptor for. A static entry (the same one C-PAD3 already names: am_pad_quirk_cpro(vid,pid),
       am_pad_quirk.h) consulted beside the learned list in E15 (usb_enum.c:909) makes the first enumeration identical to the replug in #57 (rd=skip), after which the pad is walked from the STORED
       descriptor exactly as on the RP2040 (main.c:513-514). Cost: an amendment of ADR-0090 A2.1 rule 2 / D11.4 (a named device in the rule), a static const table that U4/K4 forbid on core 3 (so core 0 walks it once at
       init and publishes the am_pad_map_t in a cell, the way R0573 puts the keymap in kbt: R0573 KB-10.1), and the "late drop" stays for any OTHER device. Evidence it works: 355 s stable at S2b #57-#95, 215 s of play at
       R0472 sitting 3, the Shinobi session at R0565. It decides the question by construction, by the same device-specific route the RP2040 took, at the cost of one more named device.
  D-B. READ 0738:2217's DESCRIPTOR ON THE BOARD: P5 retains each HID interface's report descriptor (a copy out of the shared control buffer before the next request) and the [USBH] hid record gains a hex dump
       (a few log lines for 49 to 123 bytes: no ROM or ADF byte). One sitting then yields the bytes; a host test decodes them with the walk; a later release (or this one's second sitting) maps them. Needed ANYWAY for any
       generic pad (a non-Competition-Pro joystick has no stored descriptor); not needed for the Competition Pro if D-A is taken.
  D-C. BOTH: D-A for the shipped path and D-B's dump kept as a diagnostic record, so that if the device ever appears as 0738:2217 (a request made by another route, a unit that is in that mode at power-up) the
       sitting shows its descriptor and the pad is reported unsupported visibly (DEV_STATUS bit 2, which the Pi ignores today, R-PAD1) rather than silently dead.
  D-D. DO NOTHING ABOUT THE FORK and accept the first-boot drop: the joystick would be dead on the first enumeration of every boot until replugged (the guest sees DEV_STATUS 0x06 or nothing) - rejected: it is today's
       RP2040 behaviour made worse (the RP2040 never drops it) and violates "the same devices as today" (Q6 a).
  Recommended: D-C (D-A plus the dump). Whether the static entry is acceptable is a rule-set change and the choice is his (domande.md Q1).

4.5 What P5 can NOT claim without the board: that the first-boot skip holds on EVERY cold plug (S2b's skip was a replug), that 0079:181c does not switch after hours, and that 0738:2217's layout works. HK-P1..HK-P3 (section 9).


5. DEPENDENCY ANALYSIS
----------------------

5.1 Foundation. R0568 and everything before it: FROZEN, in main (no wait). R0572 (External Drives P3): open, in Gate 4, not in main; P5 is disjoint from it in src/ and shares only the files R0573 shares
  (root CMakeLists.txt's verify DEPENDS line, tests/check_component_observation.sh, tests/r0542_frozen_view.py, tools/check_rpi4_boot_image.sh, the AMINDS_USB_HOST block's neighbourhood in
  src/hal/rpi4/CMakeLists.txt, the state files, CLAUDE.md's table). R0561 (held, SIMD Paths): machine-side, disjoint.
5.2 R0573 (P4): RATIFIED, Gate 3 NOT started, not frozen, not in main. P5 BUILDS ON ITS UNFROZEN ARTIFACTS: the wire cells and their protocol (KB-4), the K range and its checker (KB-5, ADR-0090 A3), usb_kbd.c's
  structure (stage, publication, arm test, held pipes), the "kbd" pipe flag, the glue's init through kbt, the stat words, the status line's input block, option AMINDS_USB_KBD, T-WIRE's UART-path comparison and the
  fake xHCI's keyboard device, the reader's counters. Freeze Before Progress (CONCURRENT_RELEASE_PROTOCOL rule 3, first bullet): P5's GATE 3 cannot be cut until R0573 is FROZEN AND MERGED. Gates 0-2 (texts only,
  no code) may run now in parallel, as R0573's did with R0572, with one caveat: P5's text cites R0573's spec by KB-n.m at revision 5; if R0573's Gate 3 or 4 changes a clause, P5's Gate 1 text is re-read against the
  change before its Gate 3 (a "re-base note" in P5's Gate 3 record) - the text is not frozen until R0573 is.
5.3 INTEGRATION ORDER (rule 4: serial, in ID order, the full suite after each merge): R0572 -> R0573 -> R0574. A full-suite failure after any merge halts the queue. R0574's Gate 3 is cut from main after R0573's
  freeze-merge; its tests-first work (host proofs that need no R0573 code: the descriptor decoder, the mouse converter, the pad mapping against recorded reports) could start earlier on a branch from main but
  its glue tests need R0573's fake and cells; so nothing is cut before the merge.
5.4 Declared regions (rule 3, the pairwise check against R0573, to be recorded as evidence at P5's Gate 1; the sets the Gate 0 expects): NEW: src/hal/rpi4/usb_ptr.c (the mouse and joystick glue; name proposed), tests under
  releases/R0574_USB_Mouse_Joystick/tests/. SHARED with R0573 (so P5 is NOT disjoint: it is sequenced after, not concurrent): usb_cells.h (stat words; a pad-map cell if D-A), usb_host.h (the pipe's kind flag
  generalising "kbd"; the slot's retained descriptor if D-B), usb_enum.c (E15's skip test; the mount hook at E16; the pipe-event call; the unmount calls; the SET_PROTOCOL step for class 3/1/2), usb_worker.c (the
  floor/keep-alive call in the poll; DEAD's unmount), usb_boot.c (core 0's init of the pad map), kbd_input.c (none expected: the drain is the same loop), main.c (status line input block), the board CMakeLists (the option
  and the unit objects' flags), tests/check_usb_worker.sh and tests/usb_worker_scan.py (the K range's closed lists), the three drain checks (none expected), check_usbhid_move.sh (M6 amended by name for the mouse and pad
  units, as R0573 amends it for the keyboard's six).
5.5 New architecture or state? (the model decision, rule 10-14). Candidates examined:
  (1) a pointing/switch glue on core 3 beside the keyboard's: the same pattern (units unchanged, glue file, wire, counters). NOT new.
  (2) the K range grows (R-USB-KBD-RANGE, O2): the mouse and pad units need function pointers (am_mouse_out_fn) and the walk's bounded loops; the K1 closed list, K2's literal indirect-call counts, K3's address list,
      K8's table of callbacks all gain entries; the units' objects must show .rodata/.data/.bss of size 0 (K4): am_pad_quirk.o's 123-byte table and am_pad_report.c's switch (-fno-jump-tables is already in K5) are the
      two places that bite (the table: core 0 builds the map; the switch compiles to compares). This is R0573's own "additive rules" reading (R0573 Gate 2 judged it a change of the LIST); if P5's Gate 1 finds that a
      THIRD range or a change of a K rule's MEANING is needed, that is new architecture and this record's decision is revisited ONCE, by its own named escalation (below).
  (3) the retained report descriptor and the walk on core 3 (D-B): new worker state (a per-pipe map, ~70 bytes) but no new mechanism: the walk is pure and bounded (am_hid_descriptor.h: "No SDK, no libc, no
      allocation, every loop bounded"); D-A moves even that to core 0 for the one device.
  (4) the rule-2 amendment (a named device): a text change to a ratified rule, not a mechanism.
  DECISION (once, rule 10): Sonnet 5.5 at Gates 0 to 5; the blind Gate 2 on a fresh Sonnet reviewer; ONE named escalation: a Gate 2 finding that P5 needs a third range or changes a K rule's meaning, an unexplained
  rule-L, structure-check or hot-loop finding, or the identity question turning out to need a new device-descriptor mechanism, goes ALONE to gate-architecture-review (Opus) or gate-deep-investigation (Fable) as the
  finding's kind says - never the whole Gate. Gate 0 ran on Sonnet 5.5, the model in force: no deviation. The arguable point, stated: if reading (2) is wrong the policy's "new architecture" trigger fires; R0573's
  blind review (docs/gate2/review_1.txt NEW-1/O4) judged the like case a change of the list, and P5's additions are of the same kind (more entries in closed lists).


6. WHAT P5 MUST DO (the design space, [CONV] each, for Gate 1 to take or change)
------------------------------------------------------------------------------

6.1 Shape. One release, option AMINDS_USB_PTR (macro AM_CORES_USB_PTR; working name), needs AMINDS_USB_KBD (so the wire, the K range and the tables exist; one input source per image stays: the wire carries
  all three families), off by default; with it OFF every image is cmp-identical to the base (T-ID as R0568 AT-2 and R0573 AT-2). The image that P5's sitting reads is the keyboard image plus pointing:
  one SEQ stream, one packetizer (O1).
6.2 The duties on the virtual wire. A1.2 (13) (DEV_STATUS once a second) and (16) (a sample every 8 ms) exist because a UART can lose bytes and the Pi's gap rule needs samples to arrive when nothing moves
  (am_mouse_report.h, "The unconditional report floor"). On an in-memory ring with backpressure and a counted last-resort drop (KB-6.8) the loss they guard against is not physical; yet A2.4 names them as
  owed and the Pi model's recovery of a lost attach (A1.2 (13)) and of a lost button word (A1.2 (12), the floor) are the ratified behaviours the guest sees. [CONV, session's] Carry both as ratified
  (A2.2 (3): "the same events"), for the mouse as the RP2040 does; do NOT invent them for the joystick (the RP2040 sends neither for a pad: main.c:465) - "the same events in the same order". The cost is
  125 frames a second (625 bytes a second) plus 1 a second into a 512-byte ring drained at up to 16 bytes a call, 28,300 calls a second (R0573 KB-10.2): negligible; the per-field effect on core 0 is one
  PTR_BTN event 6.25 times a field into the port queue (4,096 events) and the pointing model: today's RP2040 path does the same. The arguable point for Gate 2: "should an in-memory wire carry a keep-alive at all?"
  (Smallest Correct Change says carry it: it is the ratified behaviour; a later release may drop it with its own text.) The timers run in the worker's poll, never in a report completion (the RP2040's rule, main.c:455-458),
  using core 3's existing counter (usbh_hw_now; the worker polls ~13,184 times per Amiga second, S2b, i.e. every ~76 us).
6.3 Mouse: mount: first interrupt-IN pipe of an interface with cls 3/1/2 -> SET_PROTOCOL(boot) (and SET_IDLE 0 as R0573's order) -> am_hid_mount_add (a mouse tracker of its own, as g_mouse_mount: a mouse's unplug
  must not touch the keyboard's presence, main.c:57-62) -> am_mouse_report_init -> DEV_STATUS attached; report: copy the controller's buffer out BEFORE the re-arm (R0573 KB-6.4 (b)), accept len 3..n (the buffer's
  mps 4 gives 4), am_mouse_report_feed; worst frames per report 3 (BTN, DX, DY) = 15 bytes; unmount: DEV_STATUS 0x00. The arm test generalises to "free >= the worst report of the pipe's kind" (15 for a mouse, 5 for a
  pad, 100 for a keyboard) with the same held flag. The CPI stays 1000 [CONV R0473, owner Francesco].
6.4 Joystick: pipe kind 'pad' = HID, cls 3/0/0, not a mouse or keyboard; its map from (D-A) core 0's walk of the stored descriptor when the device is 0079:181c, else (D-B) the walk of the retained descriptor on core 3;
  unsupported -> DEV_STATUS 0x06 (SWITCH | UNSUPPORTED) and no reports requested, as main.c:352-355 - on core 3 "no reports requested" means the pipe is not armed (a flag, not a P3 change), but P3 arms all HID pipes
  at E16 for the COUNT; a decision for Gate 1: either arm and drop (counted, as KB-6.10) or skip the arm for an unsupported pad. SW_STATE only on change; at mount DEV_STATUS 0x03; unmount: SW 0 and DEV_STATUS 0x02.
6.5 The first-enumeration fork (4.4 D-A) as the recommended path; the lineage reader of R0568 (spec rev 7) keeps working unchanged because the identity simply stays one.
6.6 The checks. check_usb_worker.sh's K range gains the mouse and pad units and the new entry points (usbh_ptr_init/mount/unmount/report/dead/arm_ok/hold_poll/tick; names proposed) with the same self-test
  discipline (one mutant per rule and per clause); K4's size-0 test on the units' objects is the proof that no table sits on core 3 (am_pad_quirk.o stays core-0-only and its const table never reaches the K range;
  K1's closed list must NOT contain a function of am_pad_quirk.o: the check says so). The units are NOT edited (A2.2 (3)); R-USB-KBD-RANGE is closed by the text that amends A3.
6.7 Texts owed before code (A2.4 and Manifest 6.3; each drafted at Gate 1, a blind Gate 2, his ratification): ADR-0090 Amendment A4 (A3 is R0573's: the second to land takes the next letter): the K range's second
  tenant, E15's static skip (A2.1 rule 2 amended by name), R0568-6/-4 not touched; ADR-0093 Amendment A1 (the wire's other two families, the arm test's generalisation, the floor and keep-alive on the wire; or a
  small ADR-0094 if Gate 1 finds the keyboard's ADR cannot carry it: Gate 1's choice, with Francesco's final authority); ADR-0034 A2.4 annotations (the row "A1.2 (13) and (16)"); the packet contract's section 3
  (who sends DEV_STATUS under variant D). ADR-0086 is not touched (the menu's pointing filter exists: kbd_input.c:112-120).


7. THE IMAGE, THE REFUSALS, THE RULE-L RISK
-------------------------------------------

7.1 The image = AMINDS_USB_HOST + AMINDS_USB_KBD + AMINDS_USB_PTR, the shipped configuration without DF1-DF3 (his D2 a at R0573: the pair USB+drives is P6's; R0572-1 stays). R0568-4 (no hash image with the host) and
  the board-hash boot are untouched and stay P6's (R0573 KB-12.8). The Oracle row is P6's.
7.2 Rule L: the new load on core 0 is the drain of 125 PTR_BTN frames a second plus pad changes - the same events the UART path delivers today, minus the PL011 flag read. P5's Gate 3/4 owes its own reading on its own image
  (R0568's freeze record section 5: "the amenders owe it"): rule L on Spooky Town with the keyboard, the mouse and the joystick attached, in every window up to "menu opened" (criterion); the core-0 probe image
  records the drain slot with the floor flowing (information).

8. THE SITTING PLAN (minimum board runs; his table form; Italian sheet at Gate 1)
-------------------------------------------------------------------------------

8.1 What the PC decides first (so the board is asked only for the rest): the mouse converter and the pad mapping on recorded reports; the walk on the 123-byte descriptor (the 9-byte report decoded: hat 16/4, X 24/8, Y 32/8,
  buttons 0 and 1) and on the HID spec's own example (Appendix D.1) and on bSize-3 items; the wire against the UART path on recorded mouse and pad streams (T-WIRE's form: same events, same order, same counters);
  the glue against R0568's fake xHCI extended with a low-speed mouse behind the TT and a pad (the fake models the drop at E15 and the return under another VID:PID: R0568 has the drop model, ADR-0090 U7); the
  K range on the linked ELF with its self-test; T-ID (OFF images identical); the reader on every injected failure below.
8.2 The boots (one visit; P5's own sheet; sha256 at Gate 3). Devices: the keyboard (the receiver), the Logitech mouse 046d:c05a, the Competition Pro cold-plugged BEFORE power-up on the lower black socket (S2b's
  socket map: upper blue = hub port 1, upper black = 3, lower black = 4, lower blue = 2), the Pico plugged and idle:
  | boot | kernel (folder)                                          | log name          | to verify |
  | 1 | kernel8-r0574-s3b-f (USB host + KBD + PTR, drives off)      | r0574_s3b_f.log   | Spooky Town: rule L in every window up to "menu opened" (criterion) with the three devices attached; then F12 -> Workbench 1.3 diskette -> Ctrl-Amiga-Amiga: the pointer moves in the right directions, left and right buttons act, (middle if his mouse has it: information); F12 -> the joystick title (Shinobi, as R0565) -> reset: it moves and fires; unplug and replug the joystick on another socket; unplug and replug the mouse |
  | 2 | kernel8-r0574-s3b-p (the same with AMINDS_CORE0_PROBE)      | r0574_s3b_p.log   | the drain slot with the floor flowing, against R0573's figure and the UART's (information); counters sane; no rule-L criterion (R-DM-PROBE-L) |
  Rollback: kernel8-r0569-shipped. If R0573's sitting S3a is still pending when both images exist, they may join one visit (his choice at Gate 4). No third boot.
  The joystick title is Shinobi (the "today": R0565 boot 1, "tutto ok") or Bubble Bobble (R0472): the session picks Shinobi; its diskette comes from /aminds/disks, never copied into the repository.
8.3 Counters (proposed names, so a failing sitting diagnoses itself; a prefix pt/pd on the stat words): pt_rep (mouse reports taken), pt_short (len < 3), pt_fr (frames written), pt_floor (floor frames),
  pt_stat (DEV_STATUS keep-alives), pt_prot (SET_PROTOCOL outcomes), pd_rep, pd_chg (SW_STATE changes), pd_fr, pd_skip (rd=skip taken), pd_map (core 0's walk result: ok / unsupported), pd_unsup; the shared kb_drop/kb_hold
  generalise to a drop and hold per kind. Identities (cross-checks as inequalities, R0573 KB-13.5's form): frames written == frames of the three kinds; wire_rd <= wr; floor frames >= 125 per second of mouse presence minus tolerance.
8.4 Every foreseen failure, injection on the PC, signature (Gate 3 injects each before an image is delivered; "NS" = declared not separable in advance):
  P1  the mouse's SET_PROTOCOL STALLs behind the TT: fake STALL; pt_prot stall, mouse reports kept or skipped per Gate 1's rule; signature = prot=0/1/0 with pt_rep > 0 or 0.
  P2  mouse reports shorter than 3 or a 4/5-byte report with a wheel: fake; pt_short vs pt_rep, wheel read past, no frame from a short one.
  P3  Y or X inverted: host test on recorded reports (the identity mapping against HUT 4.2 and node017F); on the board it is his answer "il puntatore va nella direzione giusta" - NS from success in the log, decided by him.
  P4  buttons swapped or middle missing: host; his answers; the PTR_BTN word in the log counters (pt_fr) cannot show which button: NS in the log.
  P5  the floor not running (the tick not called from the poll): fake clock; pt_floor 0 while pt_rep > 0 and the mouse mounted; distinct from P6.
  P6  DEV_STATUS keep-alive not repeated: pt_stat stays 1 after 3 s of mouse presence.
  P7  the pointer drifts or windup after a burst: host (the converter's cap, 4*127*cpi); NS on the board except by his "il puntatore si ferma quando mollo il mouse".
  P8  ring full with three families: hold or drop counted per kind; drop of a group with DEV_STATUS detached; the bridge's release-all (A1.2 (12)): clear_pointing; signature = kb_seq_gaps > 0 with drop > 0.
  P9  two producers' frames interleaved with a torn frame: the stage per call and the whole-group publication (KB-6.6): T-CELLS' reorder model; kbd_bad_frame > 0 with drop 0.
  P10 the pad's first enumeration drops (the static skip absent or not consulted): fake pad that leaves at the request; hid rd=dropped then dev 0738:2217; pd_skip 0; pd_map unsupported or none; DEV_STATUS 0x06 or silence; the
      log shows the identity change as in S2b #29-#35: separable.
  P11 the static skip taken but the stored map not published (core 0's walk failed or the cell's magic wrong): note record "ptm"; pd_map fail; pad unsupported, host stack unaffected (the kbt pattern, KB-4.5); distinct from P10 by pd_skip 1.
  P12 the walk's offsets wrong (a report-ID or bit-order error): host on the 123-byte descriptor and a report-ID descriptor; on the board a stuck or rotated direction: his answer; pd_chg > 0 with no guest effect = the mapping, not the wire.
  P13 the stick's axes read as a hat (or the reverse): host (both shapes); the Competition Pro's hat never moves: pd_chg only from X/Y.
  P14 a held direction at unplug stays closed in the guest: fake unplug with sw != 0; SW 0 frame then DEV_STATUS 0x02, the model clears (R0472 research, "the two device classes detach separately"); dm_orphan 0.
  P15 replug on another socket: the lineage rule of R0568 rev 7 (one device, two VID:PIDs) still reads; pd_skip 2; reports after the replug.
  P16 the pad's identity switches mid-session after the skip (the 0079 -> 0738 change without a request): a gone + new dev record, pd_map unsupported for the new identity (D-B's dump prints its descriptor); this is the
      one failure that teaches 0738:2217's layout: INFORMATION, not a FAIL if the pad recovers by replug.
  P17 rule L fails with the three devices attached: a FAIL (criterion); the probe's slots (boot 2) say where; a corrective release.
  P18 the guest does not read the joystick in the title (the title polls POTGO or JOY1DAT differently): his answer "si muove e spara" = no with pd_chg and the model's counters (kbd_input's `fields`, `steps`) sane: the title or the
      Amiga-side model, not the wire; INVALID for the wire, a finding for the model (R-DM-JOY's form).
  P19 K-range violations (an indirect call outside the units' literal counts, a table in a unit object, a memset): K1-K4 mutants, each failing its rule alone.
  P20 stack over 4,096 (the walk or the mouse chain deeper than the keyboard's): K8's mutant, the painted mark.
  P21 INVALID classes as R0573 KB-17.3 (no boot line, a reboot, a wrong banner or sha, a late capture, a wrong folder, power or cable lost): not a reading; one repeat.
  P22 the mouse or joystick plugged in the wrong socket or the receiver asleep: NS from a device-side loss; his answers.
  (The reader reads each cause injected; the table is printed "N of N" as R0572's and R0573's. Tests/target/inject_s3b.py is P5's own.)


9. HYPOTHESES (signatures written BEFORE the sitting)
-----------------------------------------------------

HP1 SET_PROTOCOL(boot) and SET_IDLE complete or STALL harmlessly for the LS mouse behind the TT. CONFIRMED: pt_prot ok >= 1; REFUTED: a failure that abandons the mouse.
HP2 With rd=skip on the FIRST enumeration the Competition Pro stays 0079:181c for the whole session and across a replug. CONFIRMED: no "gone" with reason detach before his unplug, no dev record with VID 0738; REFUTED: P10's/P16's signature.
HP3 The stored descriptor's 9-byte report arrives on the Pi as on the RP2040 (endpoint mps 64, 9 bytes). CONFIRMED: pd_rep > 0 with len 9 in the records; REFUTED: another length.
HP4 The joystick moves and fires the guest in Shinobi as on the RP2040. CONFIRMED: his answer and pd_chg > 0.
HP5 The mouse pointer follows the hand in the right sense at CPI 1000 and the buttons act. CONFIRMED: his answers; "feel" is information (the CPI convention).
HP6 Core 0's drain with the floor costs no more than the UART's (information, R0573 HK6's form).
HP7 Rule L holds on Spooky Town with the three devices up to "menu opened" (criterion).
HP8 Unplugging the joystick or the mouse leaves nothing held in the guest.
HP9 (information) 0738:2217's descriptor, if it appears (P16), and whether the walk accepts it.


10. RISKS
---------
R1 The static skip is a named-device rule in a ratified rule set (domande Q1): a reviewer may call it a hack; the answer is C-PAD3's precedent (ratified, 2026-10-03) and the evidence of 4.2 (4); the alternative D-B costs a diagnostic sitting.
R2 Building on R0573's unfrozen text: drift (5.2); mitigated by the re-base note and by Gate 3 only after its merge.
R3 K range growth: the checker is the project's proof tool and the units must run unedited; a unit that cannot satisfy K4 without an edit (am_pad_report's switch if the flags fail) forces a Gate 1 revision. 
R4 The 802 reports of the mouse were received without SET_PROTOCOL (1.5); a mouse that stays in report protocol after the request (a device that ignores SET_PROTOCOL) may send another layout: P1/P2 are the signatures.
R5 Inherited conventions without a primary source: the hat origin (2.2), the CPI 1000, the port pair, the quarter-travel threshold (C-PAD2): all inherited, owners recorded; none exercised by his devices except CPI.
R6 Sitting count: the plan was three sittings, P4's split made four, P5 one (S3b) = five with P6's acceptance sitting; the minimum is held (two boots, one visit).
R7 The first boot after power-on with the joystick cold-plugged is the case the S2b did not exercise under skip (S2b's skip was a replug): HP2 is read once; a FAIL is a corrective release.


11. BLOCKING FINDINGS
---------------------
None. One premise of the brief is corrected (0.2). Open questions for Francesco: two (docs/gate0/domande.md). A citation that does not carry its claim: none found; one prior text's citation (firmware main.c:324-332 vs HID 7.2.6) is
recorded as wrong (1.5), not relied on.
