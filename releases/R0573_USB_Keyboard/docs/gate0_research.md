R0573 - NATIVE USB INPUT, P4: THE KEYBOARD END TO END - GATE 0 RESEARCH RECORD
=============================================================================

Date: 2026-11-26. Branch r0573-gate0, from origin/main 309cece5 (R0568 FROZEN and merged; main has since moved by two documentation-only commits,
  3eb586e9 and 916b033b, which change no file this record cites).
Model in force: Sonnet 5.5 (claude-sonnet-5-5), the Gate Model Policy's Gate 0 model (CONCURRENT_RELEASE_PROTOCOL.md rules 10-13). No deviation to
  record. No subagent ran: every reading below was made by this session, in the text layers and the trees named. .claude/settings.json carries no
  model key.
Standing: Gate 0 of a release (Manifest v2.2 section 11; Roadmap v2.4 section 9B, P4's row). Research and dependency analysis only. No src/ change.
  Nothing was built, no test and no verify was run (R0572's verify holds /home/francesco/aminds-build/.timing.lock). Nothing was run on the board and
  none will be: the board is Francesco's alone.
Non-normative where it disagrees with the Manifest, the Roadmap, a ratified ADR or the active state file (section 11.1).

Files of this record (all under releases/R0573_USB_Keyboard/):
  docs/gate0_research.md     this record (cited "R0573 G0 n.m")
  docs/gate0/domande.md      the questions for Francesco (Italian)
  docs/gate0/sources_r0573.md the sources read, their pins, what each carries
  R0573_USB_Keyboard.md      the Release Document draft

Grades, as R0568's: [PRIMARY] a source ADR-0088 S1 makes primary (xHCI 1.2c, USB 2.0, HID 1.11, HID Usage Tables 1.7), read at the cited page;
  [AHRM] the Amiga Hardware Reference Manual, 3rd edition, which Manifest 4.3.1 makes Authorized Technical Ground Truth, read in the ADCD 2.1 HTML cache
  at the cited node; [REPO] this repository at 309cece5 (or the named branch); [OBS] a board observation already on record; [HYP] a hypothesis, to be
  read on the board; [INF] this record's inference; [CONV] a convention this record proposes, with its reason (Manifest 7.2); [EXT] a statement about a
  tree outside the repository, hypothesis-grade (ADR-0088 S2's class) and used here ONLY to describe what the RP2040 path does today, never to decide
  what the Pi does (see 2.6). Every fact below is ESTABLISHED ([PRIMARY], [AHRM], [REPO], [OBS]) or a HYPOTHESIS ([HYP], [INF], [EXT]).
  Circle, Linux and U-Boot were NOT consulted at this Gate 0: P4 has no PCIe, VL805 or tag subject (their only admitted subjects, ADR-0088 S2), and
  WinUAE and vAmiga were not consulted either: the Amiga side of P4 changes nothing that the guest sees (1.3).


0. WHAT P4 IS, THE PREMISES, AND WHAT IS OWED TO IT
---------------------------------------------------

0.1 The row. Roadmap v2.4 section 9B, P4: "The keyboard, end to end - SET_PROTOCOL(boot), SET_IDLE, interrupt IN, the portable units on core 3, the
  virtual wire, F12 to the menu, the Caps Lock LED, hot-plug"; proved on the host by "the wire's output against the UART path's on recorded frame
  streams (A2; findings section 5); the board"; risk medium. The milestone's objective (same section): "the guest receives the same events, in the same
  order and through the same boundary, as it does from the RP2040 today (A2, A6)". Model: "Sonnet; P4, P5 and P6 run Sonnet, with Opus only if their
  own Gate 0 finds new architecture or state" (decided in section 6).

0.2 His decisions that bind P4, each a premise, none reopened here (Roadmap v2.4 section 9B, "His decisions"; NATIVE_USB_INPUT_MILESTONE_STATE.md):
  - "decisione b" (2026-11-21): Circle consult-only.
  - "tutte raccomandate" (2026-11-21) to Q1-Q10: Q2 a (ADR-0034 A2, variant D: the Pi decodes HID on core 3 and emits the same event stream over an
    in-memory link); Q5 a (one source per image, chosen at build time; the RP2040 the default until P6); Q6 a (the same devices as today); Q7 a
    (core 3 to the USB stack, polled, no interrupt); Q8 a (the Caps Lock LED lit by SET_REPORT when the lock changes); Q9 a (done at P1).
  - "a: tutte raccomandate (Recommended)" (2026-11-22) to N1-N7: N2 a (P1's only code was the move; "the virtual wire is born in P4 with the keyboard");
    N3 a (the rollback lasts until the closure of the first milestone opened after P6's freeze).
  - "dobbiamo ridurre al minimo e all'essenziale i run sulla board" (the sitting rule).
  - "Default images byte-identical until P6" (U8; ADR-0086 D8's precedent): every P4 addition sits behind a build option, off by default.
  - His open decision, named by the state file: "P5 (mouse and joystick) may merge into P4 (his decision at P4's Gate 0)". It is question D1 of
    docs/gate0/domande.md. This record plans for it both ways (section 4.10).

0.3 What earlier ratified texts and records OWE to P4. This is the P4 inventory; each line is a thing P4 must do, with where it is owed.
  O1  ADR-0034 A2.4's table [REPO docs/adr/0034-keyboard-serial-input-and-external-input-offload.md, A2.4], rows that name P4:
        (a) the packet contract section 1 (link layer), its title and preamble: "a third link, the in-memory link (the virtual wire)";
        (b) the contract section 3 and its "The RP2040 sends STATUS attached ... (the RP2040 owns the lock)": who sends STATUS attached at link
            bring-up under D, and the lock's owner named as the virtual keyboard MCU; section 6's codec comment;
        (c) ADR-0068 D4 and A1.D3, and ADR-0034 D4's "over UART (baseline) or SPI": core 0's drain of the in-memory link;
        (d) ADR-0086 D1.6 (the firmware/Pi compatibility table), D2.5, D2.6, D2.7 ("the RP2040's lock moved", "agrees with the RP2040's", "detected on
            the RP2040") and D2.9's property P2: "under D the producer and the consumer are one image";
        (e) the Caps Lock LED by SET_REPORT(Output) (Q8 a);
        (f) A1.2 (13) and (16) (DEV_STATUS once a second; a pointing sample at least every 8 ms) and the other glue duties of A2.2 (3): the keyboard's
            STATUS with the keyboard (P4), the pointing and switch duties with the mouse and the joystick (P5, or P4 if P5 merges);
        (g) the checks that pin the drain's shape: tests/check_component_observation.sh, tests/check_input_integration.sh, tests/check_uart_overrun.sh;
        (h) R0566's check row M6 ("no Pi image links a unit", releases/R0566_USB_Sources_And_Move/tests/host/check_usbhid_move.sh:20, :269-289):
            "until P4, which amends this row by name".
      Each is "a text of its own, drafted at the release that first needs it, put to a blind Gate 2 and ratified by him before code" (A2.4's own
      sentence; Manifest 6.3).
  O2  ADR-0090 and its register: R-USB-HID-CLASSREQ ("no SET_IDLE / SET_PROTOCOL sent (A2.6 (a)); P3, then P4"), R-USB-RULEL-S2 (rule L with core 3
      live: held in all 99 windows at S2b, information), R-USB-LSFS-SPEED (open, "owner P4"), R-USB-PIPE-PARENT (trigger-only), R-USB-KBD-SILENT (closed by
      S2b: H35 CONFIRMED).
  O3  R0568's freeze record, section 5: "no rule-L reading or board run is owed at this merge. The ADR-0086 amenders owe it: R0572 and Native USB P4"
      [REPO releases/R0568_USB_Enumeration/docs/gate5_freeze.md:87].
  O4  ADR-0086 Amendment A3 (R0572, on branch r0572-gate0): "The letter A3 assumes this amendment is ratified before Native USB Input P4's (which amends
      D1.1, D2.5's wording and the F12 path); the second to land takes the next letter" [REPO origin/r0572-gate0:docs/adr/0086-disk-menu.md, line 852 of
      that branch's file]. P4's amendment of ADR-0086 is therefore A4, if R0572 lands first (section 5).
  O5  R0568's S2b findings handed on: the keyboard delivered 138 reports on DCI 3 (if0, class 3/1/1) with no FS split error, H34 and H35 CONFIRMED
      [OBS releases/R0568_USB_Enumeration/docs/gate4/s2b_record.md]; the joystick shows two identities, 0079:181C and 0738:2217 (P5's matter).
  O6  R0572's refusal R0572-1 and register row R-XD-USBXD: AMINDS_EXT_DRIVES=ON with AMINDS_USB_HOST=ON is refused "until an image carrying both is
      planned" [REPO origin/r0572-gate0:CMakeLists.txt, the R0572-1 block]. This shapes P4's image (4.9, question D2).


1. GROUND TRUTH: THE AMIGA KEYBOARD SIDE (AHRM)
-----------------------------------------------

1.1 The source and the sweep (checklist A-i). The Amiga Hardware Reference Manual, 3rd edition (ISBN 0-201-56776-8, as node0240's index header says), in the
  ADCD 2.1 HTML cache at /home/francesco/ahrm_adcd21 (745 node*.html files; ISO-8859-1; the project's earlier records call the same cache "ahrm_full").
  The sweep of the signals' and registers' names and aliases across the ENTIRE node corpus, with the A-iv-bis operational form (LC_ALL=C /bin/grep -a), the
  node LIST by the bare pattern and the contexts printed by a separate command (A-iv-quinquies):
    cd /home/francesco/ahrm_adcd21
    LC_ALL=C /bin/grep -la -iE "KDAT|KCLK|keycode|key code|handshake|SPMODE|keyboard|caps lock" node*.html | wc -l          -> 54
  The 54 nodes, each with its disposition (A-ii). "USED" = cited below or by a ratified text P4 relies on; "CONSULTED" = opened and read for this record,
  not decisive. No node is dispositioned "not read": the three raw-code tables (node019A-node019C) and the matrix (node017A) were opened at this Gate 0.
    node0172 G Keyboard Interface (opener)                        USED  1.2 K1: KCLK/KDAT, open collector, pull-ups in keyboard and computer
    node0173 G / Keyboard Communications                          USED  K2, K3, K4: 8 bits, handshake, 85 us, rotation, active-low, about 60 us/bit
    node0174 G / Keycodes                                         USED  K5: 7-bit keycode plus the up/down flag; the worked example ($35 -> 01101010)
    node0175 G / Caps Lock Key                                    USED  K6: the lock is the keyboard's; code only on press; up/down bit = LED state
    node0176 G / Out-of-Sync Condition                            USED  K7: 143 ms, $F9
    node0177 G / Power-Up Sequence                                USED  K8: plugged before or after power-up; $FD..$FE; the LED shut off at the end of start-up
    node0178 G / Reset Warning                                    USED  K9: "available on some A1000 and A2000 keyboards"
    node0179 G / Hard Reset                                       USED  K9: "Valid for all keyboards except the Amiga 500"
    node017A G / Matrix Table                                     CONSULTED  the keyboard's internal matrix: Caps Lock at (62), keyboard-side, not guest-observable
    node017B G / Special Codes                                    USED  K10: $78, $F9, $FA, $FC, $FD, $FE: generated in the CIA-A model, not transported
    node0197 8 / The Keyboard                                     USED  K11: KDAT to SP, KCLK to CNT, through the 8520's serial shift register
    node0198 8 / How the Keyboard Data is Received                USED  K12: handshake by pulsing SP low then high, >= 85 us; 10-keycode type-ahead
    node0199 8 / Type of Data Received                            USED  K13: keycodes, not ASCII; up = down + $80; positional
    node019A 8 / RAW Keycodes 00-3F                               USED  K14: positional; $30 and $2B on international keyboards; points at Figures 8-10, 8-11
    node019B 8 / RAW Keycodes 40-5F                               USED  K15: F1-F10 = $50-$59; Help $5F (so F11, F12 have no Amiga code)
    node019C 8 / RAW Keycodes 60-67                               USED  K16: qualifiers: 62 Caps Lock, 63 Control, 66 LAmiga, 67 RAmiga
    node019D 8 / F0-FF hex                                        USED  K10: the second statement of the special codes; "Caps-lock LED will blink" on self-test fail
    node019E 8 / Limitations Of The Keyboard                      CONSULTED  phantom keystrokes and N-key rollover: the keyboard's, not the guest's
    node013E, node013F, node0140, node0141, node0142, node0143, node0144, node0146, node0147   (F 8520 serial shift register, ICR, CRA)
                                                                  CONSULTED  the CIA-A side, closed by R0419 and R0420 (frozen); P4 changes none of it
    node0117, node014A  Port signal assignments (SP = KDAT, CNT = KCLK)   CONSULTED  K11's wiring
    node00F7 E / Keyboard connector pins                          CONSULTED  "Not Applicable to the A500": the A500's keyboard is a cable of its own; no register content
    node017C 8 / Interface Hardware (opener); node00F4 E / I/O connector index; node0000, node0001, node0003, node0006, node000A, node000B, node000E,
    node0011, node0031, node0060, node0102, node0183, node01AA, node01AC, node01AD, node01B2, node01B3, node01D4, node0255, node026B, node0271, node0280,
    node029F, node02AA, node02B1, node02B5                       CONSULTED  hits on "keyboard" or "handshake" in other subjects (contents, register summary, parallel port,
                                                                  joystick, disk connector, glossary, indexes, Zorro III): no keyboard-serial content beyond what is above
  The claims below were each read in the text of the node named, not from R0419's or ADR-0034's quotation of it.

1.2 What the AHRM states (read at this Gate 0, node text flattened, quoted short):
  K1  node0172: "KCLK is unidirectional and always driven by the keyboard; KDAT is driven by both the keyboard and the computer. Both signals are
      open-collector; there are pullup resistors in both the keyboard (inside the keyboard microprocessor) and the computer."
  K2  node0173: "When the computer has received the eighth bit, it must pulse KDAT low for at least 1 (one) microsecond, as a handshake signal to the
      keyboard." and "Software MUST pulse the line low for 85 microseconds to ensure compatibility with all keyboard models." node0198: the keyboard
      "waits for a handshake signal from the system before transmitting any more keystrokes" and "holds keys in a 10 keycode type-ahead buffer".
  K3  node0173: "All codes transmitted to the computer are rotated one bit before transmission. The transmitted order is therefore 6-5-4-3-2-1-0-7";
      "The KDAT line is active low"; "about 60 microseconds per bit, or 17 kbits/sec".
  K4  node0198: "After a data byte has been received from the keyboard, an interrupt from the 8520 is issued to the processor." (the SP interrupt; the
      shift-register side is node013F, frozen at R0419).
  K5  node0174: "Keycodes are always 7 bits long. The eighth bit is a 'key-up'/'key-down' flag; a 0 (high level) means that the key was pushed down, and a 1
      (low level) means the key was released (the Caps Lock key is different)". The worked example: $35 down is 01101010, up ($B5) is 01101011.
  K6  node0175 (the whole text): "This key is different from all the others in that it generates a keycode only when it is pushed down, never when it is
      released. However, the up/down bit is still used. When pushing the Caps Lock key turns on the Caps Lock LED, the up/down bit will be 0; when pushing
      Caps Lock shuts off the LED, the up/down bit will be 1."  The lock and its LED are the keyboard's. The guest sees only the code.
  K7  node0176: handshake not received within 143 ms of the last clock -> the keyboard clocks out 1s until one arrives, then sends $F9 and retransmits.
  K8  node0177: "the computer can be turned on with the keyboard plugged in, or the keyboard can be plugged into an already 'on' computer. The keyboard
      and computer must handle either case without causing any upset." Plugged after power-up, "no more than eight clocks will be needed to achieve
      sync", the garbage character "will appear as a key release". At the end of start-up: $FD, the keys held, $FE, "Finally, the Caps Lock LED is shut off."
  K9  node0178 (Reset Warning): "available on some A1000 and A2000 keyboards. You cannot rely on this feature for all Amigas." Ctrl and both Amiga keys;
      two reset-warning codes; "10 full seconds". node0179 (Hard Reset): "Valid for all keyboards except the Amiga 500."
  K10 node017B and node019D: $78 reset warning, $F9, $FA overflow, $FC self-test failed, $FD, $FE: "special codes ... 8-bit numbers; there is no up/down flag".
  K11 node0197: "The keyboard data line (KDAT) is connected to the SP pin, the keyboard clock (KCLK) is connected to the CNT pin."
  K12 node0198: "The CNT line is used as a clock ... The rising edge of this pulse clocks in the data."
  K13 node0199: "not received in the form of ASCII characters ... An upstroke of the key transmits this value plus $80 ... raw keycodes provide positional
      information only".
  K14-K16 as in the table (node019A, node019B, node019C).

1.3 What P4 changes on the Amiga side: NOTHING, and the reason is the architecture, not a hope. ADR-0034 D2's invariant ("No physical input driver directly
  changes CIA state") and D3's whole CIA-A side (SDR, SP, the handshake, the special codes, /KBRST) are unchanged by A2 (A2.6); K2-K4, K7, K8, K10 and
  K12 are modelled in the CIA-A model (frozen R0419, R0420) and never cross the packet link ("the link carries only what a key did", ADR-0034 D2). What
  the Pi's input path delivers is Ordered Input Events {MAKE, BREAK, RESET, STATUS} (+ pointing and HOST) at the port's boundary. P4 replaces the
  transport of the 5-byte frames (UART0 -> an in-memory ring) and their producer (the RP2040 -> core 3). A6: "what changes is the time a host event
  arrives (sooner: no 434 us per packet)" [REPO docs/research/usb_native/findings.md A6]; 5 bytes x 10 bits at 115,200 baud = 434 us [arithmetic].
  So the AHRM is the ground truth for what the virtual keyboard MCU must remain faithful to (K5, K6, K15, K16: unchanged units), not for anything new.

1.4 The Caps Lock LED and the A500: what is and is not documented (A-v: what the sources DO state adjacent to the gap).
  The AHRM documents the lock as the keyboard's (K6), the LED as lit when the up/down bit is 0 (K6), shut off at the end of start-up (K8), and blinked by the
  keyboard on a failed self-test (K10, node0177: bursts of one to four blinks). It documents no host-to-keyboard LED command (the keyboard's only input is
  the handshake and, on A1000/A2000, the reset line: K2, K9). So the LED is a pure keyboard-MCU function on the Amiga: under D it belongs to the virtual
  keyboard MCU (ADR-0034 A2.2 (3), "under D only, its LED, lit by SET_REPORT(Output)") and is host-facing only: the guest sees nothing new.
  What the AHRM does NOT state for the A500: how the keyboard behaves on a machine reset (K9: node0179 excludes the A500; node0178 is "some A1000 and
  A2000"). Hence it does not state whether the lock and its LED are cleared when the guest is reset. ADR-0034 D3.6 already records this gap (F-KB10) and
  refuses to invent the sequence. Today's unit keeps the lock across the reset combo [REPO src/hal/usbhid/am_kbd_state.c:52-95: am_kbd_mcu_key sets reset_sent and
  emits RESET at the combo; caps_locked is set false only in am_kbd_mcu_init, line 18, and toggled only at line 84]. On the RP2040 this is invisible (the LED is dark: A4 "today the LED stays dark"); with P4's LED
  it becomes visible: after Caps Lock on and a reset combo the LED stays lit while the freshly reset guest's software lock is off, and the next Caps Lock
  press then toggles the unit's lock to off (a BREAK of $62, a no-op for the guest) so two presses are needed [INF from am_kbd_state.c]. This is
  pre-existing behaviour made visible, not a P4 change, and P4 does not fix it (Manifest 6.5; No Fabricated Knowledge: the A500's behaviour is undocumented).
  Register row proposed: R-USB-KBD-LOCKRESET (owner Francesco; trigger his report or a primary source for the A500 keyboard's reset). A board reading is
  planned as INFORMATION (section 8, row S1).

1.5 Figures (A-iv-quater). The outbound links of every USED node were extracted (LC_ALL=C /bin/grep -ao 'href=...' per node): the keyboard nodes link
  only to each other, to node0240 (the index), to node0172, to the CIA nodes and to node019A..node019D, and (not hit by the sweep, opened for the link's sake) to node0171
  (7 System Control Hardware / Reset and Early Startup Operation: the ROM overlay and the memory map at reset), node0196 (8 / Disk Interrupts) and node019F (8 / Serial I/O
  Interface), none of which carries keyboard-serial content (their opening paragraphs read); one figure node is reached, node02E8 =
  "Hard_Pics/8-10.pic" (Figure 8-10, "The Amiga 1000 Keyboard"), from node019A; Figure 8-11 ("The Amiga 500/2000/3000 Keyboard") is named in node019A's text and
  in node01AD (the list of figures). Their GIFs are NOT in the cache (the cache holds no non-node file but a txt folder), as R0419 recorded (its table, node
  019A's row). Both are key-position pictures: the keymap's source, frozen at R0424; P4 changes no table and makes no layout claim from either figure.
  Disposition: named, not opened (no image exists to open), not decisive for P4.

1.6 The keymap constants P4 inherits unchanged [REPO]: am_keymap.h:25-37 (AM_KEY_CAPSLOCK 0x62, AM_MOD_CTRL 0x63, AM_MOD_LAMIGA 0x66, AM_MOD_RAMIGA 0x67 -
  K16), the ISO form factor (firmware/rp2040/src/main.c:74, "flip to AM_KEYMAP_ANSI here if the attached USB keyboard is ANSI"), F12 unmapped as a key
  (K15: the AHRM has F1-F10 only) and mapped as the host function MENU (am_hostmap.c:18; ADR-0086 D1.1).


2. GROUND TRUTH: THE USB SIDE
-----------------------------

All page numbers are PDF page indexes of the pinned PDFs (the text layers have "=====PAGE n=====" markers); printed page numbers differ by about 10 for
HID 1.11 (printed page = PDF page - 10). The pins: HID 1.11 sha256 206272dacaf01ff34beda038b8ed59abbb02f028394896345c393bc026795d36 and HUT 1.7 sha256
65e85bd8cb146a7ee5c905bf5ab0a12a6d6925d1c866bad609a772fbdfeb8df5 (recomputed here on /home/francesco/aminds-build/ref-notes-usb/web/specs/, equal to ADR-0088
S1's); xHCI 1.2c and USB 2.0 as ADR-0088 S1 pins them (text layers under ref-notes-usb/spectxt/ and r0566-sources/).

2.1 The class requests [PRIMARY HID 1.11]:
  H1  Set_Protocol, section 7.2.6, PDF p.64: bmRequestType 00100001b (class, interface, host to device), bRequest SET_PROTOCOL, wValue "0 = Boot Protocol, 1 =
      Report Protocol", wIndex "Interface", wLength 0, no data. "This request is supported by devices in the boot subclass." "When initialized, all
      devices default to report protocol. However the host should not make any assumptions about the device's state and should set the desired protocol
      whenever initializing a device."
  H2  Set_Idle, section 7.2.4, PDF p.62-63: 00100001b, bRequest SET_IDLE, wValue "Duration and Report ID", wIndex Interface, wLength 0. "When the upper byte of
      wValue is 0 (zero), the duration is indefinite. The endpoint will inhibit reporting forever, only reporting when a change is detected in the report
      data"; non-zero: "the LSB being weighted as 4 milliseconds"; "If the lower byte of wValue is zero, then the idle rate applies to all input reports".
      "The recommended default idle rate (rate when the device is initialized) is 500 milliseconds for keyboards (delay before first repeat rate) and
      infinity for joysticks and mice."
  H3  Set_Report, section 7.2.2, PDF p.62: 00100001b, bRequest SET_REPORT, wValue "Report Type and Report ID", wIndex Interface, wLength "Report Length", Data
      "Report". The wValue encoding is Get_Report's (section 7.2.1, PDF p.61): "Report Type in the high byte and the Report ID in the low byte. Set Report ID
      to 0 (zero) if Report IDs are not used", types "01 Input, 02 Output, 03 Feature". So the keyboard LED request is wValue 0x0200, wLength 1 [INF from
      7.2.1 and Appendix B; the report ID 0 holds because the boot descriptor has no Report ID item].
  H4  Appendix B, PDF p.69-70 (E5 of the research): "the first 8 bytes of keyboard reports ... must conform to the format defined by the Boot Report
      descriptor"; B.1 input report (8 bytes): byte 0 modifier keys, byte 1 reserved, bytes 2-7 Keycode 1..6; output report (1 byte): bit 0 NUM LOCK,
      bit 1 CAPS LOCK, bit 2 SCROLL LOCK, bit 3 COMPOSE, bit 4 KANA, bits 5-7 constant; "The LEDs are absolute output items ... the state of each LED must be
      included in output reports (0 = off, 1 = on)". So Caps Lock on = 0x02, off = 0x00 (Num Lock etc. zero).
  H5  Appendix C, PDF p.72: "Synchronization between LED states and CAPS LOCK, NUM LOCK, SCROLL LOCK, COMPOSE, and KANA events is maintained by the host and NOT the
      keyboard. If using the keyboard descriptor in Appendix B, LED states are set by sending a 5-bit absolute report to the keyboard via a Set_Report(Output)
      request." and "'Repeat Rate' and 'Delay Before First Repeat' are implemented by the host and not in the keyboard".
  H6  Appendix F.3, PDF p.84: "The Boot Keyboard shall support the Set_Idle request."; "shall send data reports when the interrupt in pipe is polled, even
      when there are no new key events. The Set_Idle request shall override this behavior"; "shall report 'Keyboard ErrorRollOver' in all array fields when the
      number of non-modifier keys pressed exceeds the Report Count" (six); "shall not maintain CAPS LOCK ... LED states without explicit Set_Report (Output)
      requests from the system"; "shall support the Set_Protocol request"; "shall, upon reset, return to the non-boot protocol".
  H7  Appendix F.4 and F.5, PDF p.85: "The system shall issue a Set_Protocol request to the keyboard after configuring the keyboard device" (scope: a "non-USB aware
      system"); F.5: "Do a Set_Protocol to ensure the device is in boot mode. By default, the device comes up in non-boot mode (must read the Report descriptor to
      know the protocol)".
  The research that sources the rows above is HID 1.11 itself: docs/research/usb_native/ev_spec_extracts.md E5 and E6 quote H4 and H6; this record re-read
  all seven rows in the text layer (ref-notes-usb/spectxt/hid1_11.pdf.txt) and does not rely on E5, E6 for them.

2.2 The usages [PRIMARY HUT 1.7], PDF p.91 and p.96, p.98, p.101:
  U1  Keyboard/Keypad page 0x07: "Keyboard ErrorRollOver" 0x01; "Keyboard Caps Lock" 0x39, "Sel", footnote 6: "Implemented as a non-locking key; sent as member of an
      array."; "Keyboard F12" 0x45; "Keyboard Application" 0x65; "Keyboard Locking Caps Lock" 0x82, footnote 12: "Implemented as a locking key; sent as a toggle button.
      Available for legacy support; however, most systems should use the non-locking version of this key." The Boot column marks F12 "4/101/104" (the leading
      digit is a text-layer artefact, [UNKNOWN]; F12 is a boot usage for the 101- and 104-key keyboards).
  U2  LED page 0x08, PDF p.98 and p.101 (11.1): "Caps Lock" usage 0x02, OOC, "Indicates that Capital Lock is enabled."
  So a USB keyboard's Caps Lock key reports a press and a release like any key (U1 footnote 6); the lock is whatever the host makes of it - here the virtual
  MCU's (am_kbd_state.c:77-87, confirmed by 1.2 K6) - and its LED is the host's duty to set (H5, H6). This matches ADR-0034 A2.2 (3)'s citation.

2.3 The transport [PRIMARY xHCI 1.2c and USB 2.0]:
  X1  A control write with a data stage: USB 2.0 section 8.5.3 (PDF p.253-254): "Control transfers minimally have two transaction stages: Setup and Status. A
      control transfer may optionally contain a Data stage between the Setup and Status stages." Table 9-2 (PDF p.276): bmRequestType D7 direction, D6..5 type
      (1 = Class), D4..0 recipient (1 = Interface); "The state of the Direction bit is ignored if the wLength field is zero".
  X2  xHCI 1.2c Table 4-7 (PDF p.193): host-to-device, wLength > 0: Setup TRT "OUT Data Stage" (2), Data Stage TRB DIR OUT, Status Stage DIR IN; wLength 0: "No Data
      Stage" (TRT 0), Status DIR IN. Setup Stage TRB: TRT field Table 6-26 (PDF p.431-432): 0 no data, 2 OUT, 3 IN. Data Stage TRB, section 6.4.1.2.2 (PDF
      p.432-434): bit 16 "Direction (DIR) ... If cleared to 0, the data stage transfer direction is OUT (Write Data)"; bit 6 "Immediate Data (IDT) ... the Data
      Buffer Pointer field of this TRB contains data, not a pointer. If IDT = 1, the Length field shall contain a value between 1 and 8"; "If the IDT flag is set
      in one Data Stage TRB of a TD, then it shall be the only Transfer TRB of the TD".
  X3  What P3's control path implements today [REPO]: usbh_trb_setup writes TRT IN whenever wLength != 0 (usb_xhci.c:150-156: "(wlen != 0u ? TRB_TRT_IN : TRB_TRT_NONE)");
      usbh_trb_data writes DIR IN unconditionally (usb_xhci.c:158-164); usbh_trb_status takes "data_in" (166-173); usbh_ctl_begin (usb_enum.c:105-137) cleans nothing
      before its doorbell and civac's only the IN buffer (line 130-132). It has therefore NO OUT data stage. SET_IDLE and SET_PROTOCOL (wLength 0, TRT NONE) need
      only new bmRequestType and bRequest constants (usb_host.h:239-252 has RT_/RQ_ for standard and hub requests only); SET_REPORT needs the OUT data stage: Setup
      TRT 2, a Data Stage TRB with DIR 0 (its one byte as immediate data, or a cleaned buffer), a Status Stage DIR IN. This is the one genuinely new transport
      mechanism of P4 (4.6).
  X4  Behind a transaction translator the control transfer is split by the controller, not by the driver: P3 already puts GET_DESCRIPTOR through the TT on the
      board (S2b: every device enumerated behind the internal hub, 2109:3431 HS, devices FS and LS) [OBS]; a control OUT through the TT is not yet read on the board
      (hypothesis HK2, section 8).

2.4 The device in hand [OBS, S2b]. The keyboard Francesco uses is a wireless receiver, 3151:4011, FS, port 3, three HID interfaces: if0 class 3/1/1 (boot
  keyboard), ep 0x81, mps 8, bInterval 1 (report descriptor 59 bytes); if1 3/0/0 ep 0x82 mps 16 (177 bytes); if2 3/0/0 ep 0x83 mps 8 (20 bytes)
  [releases/R0568_USB_Enumeration/docs/gate4/s2b_usbh_records.txt records #20-#26]. It delivered 138 reports, all on DCI 3 (if0); DCI 5 and DCI 7 stayed at 0
  [s2b_record.md]. The reports' LENGTH and CONTENT were never logged (P3 counts and does not decode, ADR-0090 D11.2); that if0's reports are the 8-byte boot
  format is HYPOTHESIS HK3 (H4 makes it a requirement of a boot interface only once SET_PROTOCOL(boot) is in force: the device was in whatever protocol it powered
  up in, H1). Whether the receiver relays an LED output report to the keyboard over its radio is UNKNOWN (HK2).

2.5 Facts that are NOT in the sources, stated so no one assumes them (A-v): HID 1.11 does not say what a boot keyboard must do on a Set_Report whose wLength is not
  1 (the Appendix B output report is one byte); does not give a time within which a Set_Idle takes effect beyond "executed as if it were issued immediately
  after the last report ... if received at least 4 milliseconds before the end of the currently executing period" (PDF p.63); and does not say whether the LED
  of a wireless keyboard behind a receiver can be driven (a property of the product, not the class).

2.6 What the RP2040 path does today, as a BASELINE only [EXT; hypothesis-grade; ADR-0088 S2's class, not admitted as a source for the Pi stack (S-TUSB)]. The
  firmware's TinyUSB, in the Pico SDK on this machine (/home/francesco/pico/pico-sdk, tinyusb version macro 0.18.0 at lib/tinyusb/src/tusb_option.h:33-35; whether
  it is the tree the flashed firmware was built from is not established: R-DM-FWHASH, the build is not reproducible against its last hash), configures each HID
  interface in this order [lib/tinyusb/src/class/hid/hid_host.c:536-600]: SET_IDLE with idle_rate = 0 ("Idle rate = 0 mean only report when there is changes"),
  for a boot-subclass interface SET_PROTOCOL(_hidh_default_protocol = HID_PROTOCOL_BOOT, line 71), then GET_DESCRIPTOR(report); a STALL to SET_IDLE or
  SET_PROTOCOL is accepted (lines 562-566). main.c:322-333 comments the same ("Device will be initialized in Boot protocol for simplicity"). Use: this describes what the
  guest receives from "today"; NO P4 decision rests on it alone (B-i). The decisions on SET_IDLE and SET_PROTOCOL rest on H1, H2, H6, H7 (4.5).


3. WHAT EXISTS TODAY
--------------------

3.1 The RP2040 keyboard path that P4 replaces [REPO]:
  - the producer: firmware/rp2040/src/main.c. The glue: TinyUSB mount callback (main.c:307-358: a keyboard interface = bInterfaceProtocol 1; am_hid_mount_add counts
    interfaces; STATUS attached once, at the first); unmount (main.c:360-375: STATUS detached once, at the last; am_hid_report_init forgets the held keys); report callback (main.c:
    377-399: am_hid_mount_has gates the report; am_hid_report_feed diffs against the previous report and calls hid_key_edge per edge, plus the host sink for F12).
    hid_key_edge -> am_kbd_mcu_key (main.c:286-291); the host sink -> am_kbd_mcu_host (main.c:293-294); mcu_emit -> am_packetizer_send (main.c:84); uart_tx (main.c:83);
    init: am_keymap_build(g_keymap, KBD_FORM_FACTOR) (main.c:506), am_hostmap_build (507), am_packetizer_init (515), am_kbd_mcu_init (516).
  - the units, in src/hal/usbhid/ since R0566 (the move): am_keymap, am_hostmap, am_hid_report, am_hid_mount, am_kbd_state, am_packetizer (the keyboard's six), am_mouse_report,
    am_pad_report, am_hid_descriptor, am_pad_quirk (P5's four). The keyboard's six are freestanding: am_hid_report, am_kbd_state, am_packetizer, am_hid_mount and
    am_hostmap use no memset or memcpy and no const table; am_keymap.c holds two static const tables (k_common, k_iso_only: lines 16, 113, 119) and uses memset
    (125, 151). They are host-tested (tests/hal/usbhid/test_am_hid_report.c, test_am_hid_mount.c, test_am_keymap.c, test_rp2040_firmware.c).
  - the link: UART0 at 115,200 baud 8N1, the frozen 5-byte packet {ver 0xA1, seq, type, arg, chk} (docs/adr/packet_contract_rp2040_pi.md; include/aminds/am_packet.h:37-56).
  - the consumer: src/hal/rpi4/kbd_input.c. kbd_input_poll (215-224) drains uart0_getc_nb into am_input_bridge_byte (src/hal/am_input_bridge.c), whose process() applies
    the SEQ-gap rule (release-all and clear_pointing before the packet), the STATUS rule (detached: release_all, present=false), the four sinks and the counters. Sinks:
    sink_event, sink_reset, sink_pointing, sink_host (kbd_input.c:89-135) with R0564's menu filter ahead of the port's queue; kbd_input_init (141-150) binds them at
    construction. The status line prints kbd_present, kbd_bad_sync, kbd_bad_frame, kbd_seq_gaps, kbd_host, kbd_host_reserved, uart_rx_overruns, in_refused,
    kbd_packets (main.c:2920-2966; the comment at 2895-2915 states the rule P4 keeps: "A sitting that cannot diagnose itself spends a board session to learn nothing").
  - the drain's call sites: hal_wait_cb (main.c:426-430, inside every UART transmit spin), ks_drain (main.c:3159-3172; 28,300 calls a second, "ORDER IS NORMATIVE":
    audio first), ks_field (main.c:3803), the R0422 stage's kbd_ingest_loop (main.c:3999-4017, not a Kickstart path). The structural checks that pin them:
    tests/check_uart_overrun.sh (1)-(5), (6) and check_input_integration.sh:101, check_component_observation.sh:689 (the "host" group names sink_event, sink_reset,
    sink_pointing, kbd_input_poll).

3.2 The current virtual keyboard path in the codebase. There is no virtual keyboard path yet: the only keyboard producer is the RP2040. What P3 shipped on core 3 is the
  transport half [REPO src/hal/rpi4/usb_*.c; ADR-0090 D11.2, H23, "a scope move disclosed"]: the interrupt IN pipes of the first four HID interfaces of each device and the hubs'
  status endpoints are armed and re-armed on each completion; the worker counts completions (usb_enum.c:182-217, usbh_pipe_event: d->xfer++, p->n++, p->len, then
  usbh_hw_civac of the buffer and usbh_pipe_arm for a non-hub pipe) and decodes nothing. The pipe record carries cls[3] (usb_host.h:337-346: dci, epaddr, ifn, armed, disarmed,
  nreset, cls[3], hid, cc, rdlen, mps), so a keyboard pipe is identified by cls[1] == 1 && cls[2] == 1. The enumeration does NOT send SET_IDLE or SET_PROTOCOL
  (ADR-0090 D11 and A2.6 (a); R-USB-HID-CLASSREQ). It requests each HID interface's report descriptor (E15, usb_enum.c:897-920) and logs its length and a 32-bit sum, and
  keeps nothing of it (the Competition Pro's "rd=dropped" rule, U7). Removal (usb_enum.c:593-640 usbh_job_to_remove; the J_REMOVE order, spec 6.10) frees the slot and logs "gone".
  The log ring (usb_cells.h: usb_logw_t, 256 records of 32 bytes, core 3 the only writer of head, core 0 the only writer of tail, stlr/ldar, "no read-modify-write
  instruction on any cell (U8)") is the pattern the wire follows in the same direction (core 3 writes, core 0 reads).
  Core 0 in a USB-host image: usb_boot_run at initialisation (main.c:4098-4135); usb0_status_field and usb0_after_status at each status line (usb_boot.h).
  AM_CORES_USB makes the guest's input stay UART0 in every P3 image (R0568, "OUT OF SCOPE").

3.3 The F12 and the menu today [REPO ADR-0086, as ratified; R0564, R0569]: F12 is HID usage 0x45; am_hostmap maps it to AM_PKT_HOST_MENU 0x10 (am_hostmap.c:18), am_hid_report's host sink
  leaves it as a HOST packet on a press only (am_kbd_mcu_host, am_kbd_state.c:97-103); the bridge's fourth sink calls am_disk_menu_host (kbd_input.c:129-139). While the menu is open
  the filter withholds key events (ADR-0086 D2.5) and records Caps Lock edges in caps_pending ("the RP2040's lock moved"); at close it pushes the lock to agree "with the RP2040's"
  (D2.6). R0572 adds F1-F4 tabs; those arrive as ordinary keys (F1-F4 = $50-$53, K15) and the tabs do not change what the keyboard sends.


4. WHAT P4 MUST CHANGE (the design space and the proposal; each choice labelled [CONV] with its reason, for Gate 1 to take or change)
------------------------------------------------------------------------------------------------------------------------------

4.1 Shape. P4 = one release, built on R0568 frozen, with a new option AMINDS_USB_KBD (working name; macro AM_CORES_USB_KBD, so tests/r0542_frozen_view.py resolves it
  OFF without a declared patch: ADR-0090 D2.1's reason). It needs AMINDS_USB_HOST (the worker) and the shipped configuration as R0568 requires it (FLIP_CORE, KICKSTART_ROM, the
  disk menu on). With it OFF every image is byte-identical to R0568's base (U8; T-ID as R0568's AT-2). With it ON, exactly ONE input source: the wire; kbd_input_poll does
  not call uart0_getc_nb (A5: two sources into one bridge would interleave two SEQ streams and two keyboard presences). The UART's TX (console and capture) is unaffected; its RX is not read.
  The Pico stays plugged and powered with nothing attached to it, as in S2b's sheet; it is never reflashed.

4.2 The units on core 3: the virtual keyboard MCU. The keyboard's six units run on core 3 UNCHANGED (A2.2 (3): "No unit, no constant, no type changes"). The glue that main.c
  carries on the RP2040 is rewritten as a new core-3 file (working name src/hal/rpi4/usb_kbd.c) around them: mount = STATUS attached once (am_hid_mount_add), unmount = STATUS detached
  once (am_hid_mount_remove) plus am_hid_report_init, report = am_hid_report_feed -> am_kbd_mcu_key / am_kbd_mcu_host -> am_packetizer_send -> the wire. The constants stay (ISO
  form factor; the host table). State: one am_hid_report_t, one am_hid_mount_t, one am_kbd_mcu_t, one am_packetizer_t, a 256-byte keymap and a 256-byte host map: about 600 bytes
  in usbh_state (usb_worker.c:17; sizeof(usbh_state_t) % 128 == 0 stays; D6.3).
  A FINDING that Gate 1 must settle, because it touches ratified text: ADR-0090 D4's worker rule set does not admit these units as written.
    - U3 (closed call graph): every direct branch target that leaves its function in the range must be a function "whose name begins usbh_ and which is defined in one of the four
      worker units; no memset, memcpy or compiler helper is reached". am_hid_report_feed, am_kbd_mcu_key, am_packetizer_send, am_hid_mount_* begin am_, not usbh_.
    - U4 (neutral includes): the four units "include only <stdint.h>, <stddef.h>, <stdbool.h>, <stdatomic.h>, usb_host.h, usb_host_hw.h and usb_cells.h; none of them names ... aminds/"; and
      "every section named .rodata* in the four objects has size 0". The units include aminds/am_packet.h (macros and static inline am_pkt_encode, am_packet.h:60-71) and am_keymap.c has
      .rodata and memset.
    - U10: "no adrp page lies in .rodata (none exists for these units, U4)".
    The ELF checker tests/check_usb_worker.sh (with tests/usb_worker_scan.py) enforces these on the worker's range.
    Two designs keep the rule set's strongest property (no .rodata in the range):
      (i) core 0 builds the two 256-byte tables at initialisation (am_keymap_build, am_hostmap_build: they run once, may use memset and the const tables, and are nowhere near core 3) and
          hands them over before it releases core 3, in a new cell of usb_cells.h written before the release-store of ctl.start (the ctl cell already works so: xhci_cpu_base is written
          before "stlr start" and read after "ldar start", usb_worker.c:187). The per-report units contain no table and no memset, so they can join the range under a short amendment:
          U3 names the unit function prefixes allowed beside usbh_ (am_hid_report_, am_kbd_mcu_, am_packetizer_, am_hid_mount_), U4 adds "aminds/am_packet.h" and the unit headers to the
          includes and keeps ".rodata size 0".
      (ii) core 3 builds the tables itself at its start (am_keymap_build): the range then contains .rodata and memset, and U3, U4 and U10 each need a relaxation.
    RECOMMENDED: (i). Reason: it keeps U4's .rodata == 0 and U3's no-memset clauses word for word (the amendment adds names, removes no clause), and the keymap's use stays the virtual
    MCU's while the table's construction, a boot-time constant, stays out of the worker. Cost: a 512-byte cell and one more start-up dependency, tested on the host (T-CELLS). Either way
    it is an AMENDMENT OF A RATIFIED RULE SET (ADR-0090 D4), which is Francesco's by ratification of the ADR text (Manifest 6.3) and goes to the blind Gate 2.
  The same amendment table carries U12 (the stack bound, 4,096 bytes: the units add frames; the painted high-water mark stk= is a reader row) and D6.3 (the state block).

4.3 The virtual wire (ADR-0034 A2.4, packet contract section 1). A single-producer single-consumer byte ring in shared memory (Roadmap v2.4 section 9B, "The in-memory link"): core 3 the
  only writer of the data and the TAIL, core 0 the only writer of the HEAD, each index in its own 128-byte cell with the data in its own cells (ADR-0075 D5 as ADR-0090 Amends row 11
  states it; ADR-0079 D2.3), release/acquire (stlr/ldar) and no read-modify-write instruction (U8), Normal Write-Back memory coherent between the cores (ADR-0090 D6.4: no
  cache maintenance on the cells). It is the log ring's twin in the same direction [REPO usb_cells.h:70-85] and is added to usb_cells_t, whose size and offsets are asserted (so the
  _Static_assert lines are amended: usb_cells.h:94-101).
  Choices for Gate 1 [CONV], with the reasons from the record:
    - Frame discipline: the producer writes a whole 5-byte frame and then publishes the tail with one stlr, so the consumer never sees a half frame by construction; the bridge's
      resync is then a defence, not a path (am_input_bridge.c:182-203, resync).
    - Size: a 5-byte frame; one HID report yields at most about 14 frames (modifier edges plus six keys, break and make) [INF]; 512 bytes (about 100 frames) holds 7 reports; the downstream
      port queue holds 4,096 events (kbd_input.c:57-61). Gate 1 sizes it from the worst report burst and the poll period.
    - Overflow: A2's text offers two answers: drop the frame (the next frame's SEQ shows the gap, the bridge releases all keys: "today's documented answer to a lost packet") or
      backpressure ("the worker can stop re-arming an interrupt-IN endpoint while the ring is full, and the device then waits (NAK)", findings A2). RECOMMENDED: backpressure as the rule and
      drop as the counted last resort (kb_drop), because a dropped BREAK strands nothing only through the gap rule's release-all, which also releases keys the user still holds; the arm
      is withheld until the ring has room for one worst-case report (14 frames).
    - Core 0's per-call bound: kbd_input_poll's loop today ends when the UART's FIFO (16 bytes) is empty. A ring has no such bound; RECOMMENDED: at most 16 bytes per call (the FIFO's depth) so
      the worst cost per call equals today's; the remainder waits for the next call (28,300 a second against a few hundred bytes a second at most) [CONV].
    - Who sends STATUS attached: the virtual MCU, at mount (A2.4 row b). The bridge treats a first packet without a gap check (am_input_bridge.c, process(): have_seq). SEQ continuity and
      its first value belong to the packetizer on core 3 (am_packetizer_t.seq).
  Core 0's side is the drain only. No core-3 code calls the port, a model or a seam (ADR-0034 A2.2 (2); Roadmap "Out of scope": "core 3 calling the input port's pushes").

4.4 Core 0's change, and the rule L risk (the thing P4 cannot decide on the PC). kbd_input_poll gains, under AM_CORES_USB_KBD, a body that loads the ring's tail with acquire and its head, copies up to
  16 bytes into am_input_bridge_byte, and stores the head with release; nothing else of core 0 changes: ks_drain, hal_wait_cb, ks_field, the sinks, the filter, the port, the boundary, the
  record sink are the same calls (checks (3), (6) of check_uart_overrun.sh keep passing for the ordering). The cost relative to today [INF, to be measured]: a load of a cache line that core 3
  writes only when a frame is produced (a few frames a second at most), against a Device-memory read of the PL011 flag register per call (uart0.c:241). It is measured, not assumed, by the core-0
  probe's "drain" slot (core0_probe.c:25-26) at S3a (HK6). Because the change is in core 0's per-line machine code, R0568's AT-3 ("no USB name reachable from core 0's per-line functions";
  spec 10.8) and the strict structure comparison are AMENDED BY NAME for this option (the drain now reads a usb_cells_t member), and check_cck_structure.sh --verify decides, per ADR-0023 D-A3.8
  item 4 as R0572 applies it, whether a Spooky Town rule-L row is a CRITERION (DIFFERS) or information (SAME). Rule L is lead_min_us >= -5,000 us in every window (R0558).

4.5 The keyboard's configuration sequence (R-USB-HID-CLASSREQ). After SET_CONFIGURATION, for each armed HID interface of class 3 subclass 1 protocol 1 (cls[1] == 1 && cls[2] == 1) only:
    E15a1 SET_IDLE  : bmRequestType 0x21, bRequest 0x0A, wValue = duration << 8 | 0, wIndex = the interface, wLength 0 (H2). RECOMMENDED duration 0 (indefinite).
    E15a2 SET_PROTOCOL(boot): 0x21, 0x0B, wValue 0, wIndex interface, wLength 0 (H1, H7).
  A STALL to either is "a valid answer" (a request the device does not support: USB 2.0 section 9.2.7 as ADR-0090 A2.1 rule 2 reads it): logged, not retried, not an abandon, not a
  disarm; but a STALL to SET_PROTOCOL(boot) means the interface is NOT driven as a boot keyboard (H6: the boot keyboard shall support it), so its reports are not decoded and the glue
  logs "kbd skip proto" (the wired boot-format assumption is the unit's: am_hid_report's 8-byte layout, am_hid_report.h). The mouse's SET_PROTOCOL(boot) is P5's (or P4's if merged:
  ADR-0090 A2.6 (b) already includes it in its "(b)" text).
  Why SET_IDLE(0) and not the device's default [CONV, B-i checked]: (1) H2 recommends 500 ms for keyboards as "the delay before first repeat", and App. C/F.4 give repeat to the host; the
  virtual MCU never repeats (the Amiga's input.device repeats from MAKE codes, K13), and am_hid_report's diff makes duplicate reports invisible, so the periodic duplicate buys nothing
  that the guest sees; (2) today's path sets 0 [EXT, 2.6], so the traffic per keyboard on the shared FS periodic path through the internal hub's TT is what S2b and the RP2040 path
  already carry; (3) fewer periodic split transactions through the single TT. The cost: a report lost or dropped between the controller and the unit is not repaired by a duplicate 500 ms
  later (a stuck key until the next change); mitigations: backpressure (4.3), the controller's retry, the removal path's STATUS detached. Independent checks for B-i: the unit's diff (host-tested:
  test_am_hid_report.c), the worker's counted completions; and HK4's reading at S3a. The alternative (leave the default) is a one-line change; Gate 1 may take it if the HK4 reading or a
  reviewer prefers the self-healing duplicate. Gate 0 does not need it settled by Francesco (it is a [CONV] with a reason, in the ADR's conventions table).
  Order: E15 (the report descriptor) is requested first today (usb_enum.c:897-920); TinyUSB does SET_IDLE, SET_PROTOCOL, then the descriptor [EXT]. The keyboard has no report-descriptor
  risk (U7 is the Competition Pro's); P4 places E15a after E15 so the Competition Pro's drop-off path is untouched, and runs it per keyboard interface only. Gate 1 fixes the order.

4.6 The Caps Lock LED (Q8 a). The lock is am_kbd_mcu_t.caps_locked, on core 3 (the virtual MCU owns it: K6, A2.2 (3)); so the LED needs no core-0 to core-3 channel. After each am_kbd_mcu_key call
  the glue compares caps_locked with the LED state last sent and, if it differs, queues SET_REPORT(Output): bmRequestType 0x21, bRequest 0x09, wValue 0x0200, wIndex the interface,
  wLength 1, data one byte (0x02 lock on, 0x00 off) (H3, H4). It is also sent once after SET_PROTOCOL at every attach, with the current lock (a replug restores the LED: K8's keyboard
  starts with the LED shut off, and the virtual MCU's lock is kept across a detach as today [am_kbd_state.c never clears it on detached]). Control requests are serialised by the worker
  (one op at a time on a slot, usb_host.h S.o[]); an LED change while one is in flight is coalesced (the last wins). A STALL, a transaction error or a timeout is logged once and not retried
  (the LED is cosmetic and host-facing; the guest sees nothing: Q8 a); a device that is removed while the request is in flight is handled by the removal path first (F12 of section 8).
  The new mechanism is the OUT data stage (X3). Options for Gate 1 [CONV]: (a) IDT=1 with the byte as immediate data in the Data Stage TRB (xHCI p.434; 1 byte is within 1..8): no DMA buffer read,
  no cache clean, and the unit test T-ENC-K pins the TRB literals; (b) a cleaned DMA buffer. RECOMMENDED (a). T-ENC-U's technique (each encoder against the spec's hand-derived literal) extends:
  Setup TRB TRT 2 and IDT, Data Stage DIR 0 and IDT, Status DIR IN (Table 4-7, p.193). The decision list also needs: the control bound (usbh_ctl_bound_ms(is_hub, wlen, mps0), usb_enum.c:135) and
  the retry rule (usbh_ctl_result_retry) read for wLength 1 OUT.

4.7 Report handling. In usbh_pipe_event the completion is today counted and the pipe re-armed immediately (usb_enum.c:182-217). P4 adds, for a keyboard pipe with its protocol set: read the
  report from the pipe's buffer (the civac is already done at line 193-194's neighbourhood: "usbh_hw_civac(usbh_pg(usbh_spg(ws, USBH_SPG_BUF)) + USBH_BUF_RING(pi) / 4u, p->mps)"), copy the bytes into
  the glue's private report (8 bytes, from the completion's p->len), THEN re-arm; the order is a rule (the re-armed TD reuses the buffer: HK-F20). A length other than 8 is counted and skipped.
  Reports from interfaces that are not keyboards (the receiver's if1 and if2, a mouse, a joystick) are counted (xfer, as today) and dropped until P5.

4.8 Hot-plug and failure. (a) A keyboard interface unmounted by the removal path (usbh_job_to_remove and J_REMOVE; the slot's "gone" record) calls the glue's unmount: STATUS detached, one frame,
  through the wire; the bridge's release_all then BREAKs every code it holds (am_input_bridge.c:65-76, release_all; the STATUS case in process(), from line 78) and sets present=false; the receiver of the frame is the bridge, so the guest
  can never be left with a stuck key by a keyboard removal, as today (contract section 3). (b) When core 3 goes DEAD (usbh_dead, usb_worker.c:84-94) or a controller error disarms the keyboard
  pipe, the glue writes STATUS detached best-effort before the worker idles for ever (so keys do not stick while "the machine keeps running and only input is lost": Roadmap, "Core 3").
  (c) A keyboard replugged: STATUS attached clears the bridge's held set (process(): memset(b->held)), the unit's previous report is reset (am_hid_report_init), the MCU's lock persists
  (as today) and the LED is re-sent. (d) Two keyboard interfaces at once (a wired keyboard beside the receiver) share the one am_hid_report_t, as on the RP2040 (main.c:40-41's single g_hid and g_mount): reports from
  two keyboards interleave their diffs and produce spurious edges. This is PRE-EXISTING (the RP2040's am_hid_mount comment: "the firmware accepts more than one keyboard rather than silently
  ignoring the second"); P4 does not change it and registers it (R-USB-KBD-MULTI), with a host test that shows the behaviour so it is not a surprise.

4.9 The image options and the refusals (R0568 D2.2; R0572-1). R0568 refuses AMINDS_USB_HOST with AMINDS_BOARD_HASH (R0568-4: "the hash image must not be perturbed") and with
  AMINDS_CORE0_PROBE (R0568-6: "one research instrument per image"), and R0572 (on its branch) refuses it with AMINDS_EXT_DRIVES (R0572-1) and makes the host a deny term of the computed default
  of AMINDS_EXT_DRIVES, so the shipped image F and H carry DF1-DF3 and the USB-host image does not. Consequences for P4:
    - The acceptance's rows need the board-hash form (the Oracle on Workbench 1.3 with typed input and the [BI] record replayed on the host) and the core-0 probe's drain cost. P4's own
      Gate 0 finds no reason that makes them wait for P6: the wire is P4's and so is its cost; "Freeze Before Progress" argues for reading them before P5 and P6 build on the wire. They require R0568-4
      and R0568-6 to be LIFTED FOR AMINDS_USB_KBD ONLY (the USB-host-only image keeps both), by ADR text that amends ratified ADR-0090 D2.2: his by ratification (Manifest 6.3).
    - The USB image carries no DF1-DF3 unless R0572-1 is lifted: after R0572 merges the shipped image has the drives and the F12 menu's four tabs, and P4's USB image would be the shipped
      configuration MINUS the drives (the menu is R0569's single-tab form under AM_EXT_DRIVES off; R0572's A3's alternatives list "The combination with Native USB admitted (no refusal)" and reject it: "a rule-L reading of an image carrying both exists on no branch; refused until planned"). P6
      must then plan an image carrying both before it can switch the default (R-XD-USBXD). Whether P4 plans it now is question D2.

4.10 Scope with P5, both ways (question D1). Without the merge, R0573 = the keyboard: units am_keymap/hostmap/hid_report/hid_mount/kbd_state/packetizer; the wire; STATUS; F12; the LED; hot-plug; P5 later = mouse (am_mouse_report, DEV_STATUS keep-alive and the 8 ms cadence of A1.2 (13), (16)), joystick (am_hid_descriptor, am_pad_report, am_pad_quirk, the retained report descriptor) and the
  two identities of the Competition Pro (S2b: 0079:181C leaves the bus at the descriptor request and returns as 0738:2217; "which identity and which report format the Amiga's joystick
  will read is a P5 matter"). With the merge, R0573 carries all of that: a larger release whose joystick part rests on an unsettled device behaviour (U7), and which needs the worker to RETAIN a report descriptor
  (the worker logs only length and sum today, usb_enum.c:1255-1257) and a second kind of per-device decode (the pad walk), plus the pointing duties on core 3 (ptr_service's once-a-second DEV_STATUS and 8 ms sample). A split by device (keyboard and mouse in R0573, the joystick in P5) is also possible
  (both are boot-protocol devices); it is offered as option c.

4.11 The ADR and the amendments (Gate 1, texts only). A new ADR (working number ADR-0093 - no other branch or file claims 0093, checked at origin/*), "Native USB Input's keyboard: the
  virtual keyboard MCU on core 3 and the virtual wire", in ADR-0089's and ADR-0090's shape (Context, Decisions D1-Dn, Amends table, hypothesis register, conventions table, Register). Its
  Amends table carries, as dated notes in the amended ADRs: ADR-0034 A2.4's rows (O1 a-g) and its D4's link text; the packet contract sections 1, 3 and 6; ADR-0068 D4 and A1.D3; ADR-0090 D2.2
  (R0568-4, -6 lifted for the option), D4 U3, U4, U12, D6.3, D6.4 (the wire's cell), D11.2-D11.4 (the reports are decoded; the class requests are sent; R-USB-HID-CLASSREQ closed), D12 (the
  hook at removal), D14 (the status field's counters); ADR-0079 D2.3's one-writer rule applied to the new cell; and ADR-0086 as its own Amendment A4 (D1.1, D1.6, D2.5, D2.6, D2.7, D2.9: the
  wording of the producer and the consumer being one image), the letter taken because R0572 lands first (O4). The checks of O1 (g) and (h) are amended where they live
  (CLAUDE.md, "Where things live": an older release's assertion amended because a ratified rule changed belongs where the assertion lives); NEW tests go in R0573's own tests/. All of it
  goes to a blind Gate 2 and his ratification before any code (A2.4). The ADR is the session's draft; the amendments are listed here so none is forgotten.


5. DEPENDENCY ANALYSIS (CONCURRENT_RELEASE_PROTOCOL rules 3, 4 and 10-14; Roadmap section 10 "Freeze Before Progress")
---------------------------------------------------------------------------------------------------------------------

5.1 The foundation. R0573 builds on R0568 (FROZEN 2026-11-25, merged to main; its worker, its cells, its enumeration, its fake xHCI and golden transcripts), R0567 (FROZEN), R0566
  (FROZEN: the moved units), R0569-R0571 (FROZEN, in main), and main at 309cece5. Everything it needs is frozen. It builds on no unfrozen artifact of R0572 or R0561.

5.2 R0572 (External Drives P3: the F12 menu's tabs F1-F4, the drive lights, the shipped image switched; ADR-0086 A3 and ADR-0091 A1 RATIFIED 2026-11-25; branch r0572-gate0, Gate 3 done at
  record level, the images built, the run sheet written, the verify running; docs/gate3_record.txt; its sitting is his and is not yet held). State: open, not integrated.
  R0572's declared regions (from `git diff --stat origin/main...origin/r0572-gate0 -- . ':!releases'`, 26 files, 1,524 insertions): CMakeLists.txt (a new test block after R0571's block, lines
  4402-4447 of the branch's file, and two edits of the verify target's DEPENDS list, lines 5358 and 5479), src/hal/rpi4/CMakeLists.txt (the computed default of AMINDS_EXT_DRIVES, lines 336-352,
  and the R0572-1 and R0571-1 refusal text near lines 861-872), src/hal/rpi4/main.c (hunks at lines 1859-1914, 2219-2290, 3520-3535, 3667-3992: the driver's statics, ks_xd_poweron, the swap boundary, the
  menu step and take), am_disk_menu.{c,h}, am_disk_outcome.h, am_fb_rpi4.{c,h}, am_menu_font.{c,h,txt}, guest.c, src/machine/am_drive.c, am_machine.c, include/aminds/am_drive.h and am_machine.h, tests/
  check_component_observation.sh (+49), check_cores_default.sh, check_smp_barrier.sh, r0542_frozen_view.py, tools/check_rpi4_boot_image.sh, tools/gen_menu_font.py, docs/adr/0086, 0091, 0092,
  EXTERNAL_DRIVES_MILESTONE_STATE.md.
  P4's declared regions (proposed; re-declared exactly at Gate 1, and a declared patch per frozen-view file at Gate 3): src/hal/rpi4/kbd_input.c (kbd_input_poll's body; an accessor if the status line needs
  one); src/hal/rpi4/kbd_input.h (one declaration if any); src/hal/rpi4/main.c (the status line's block near 2916-2966 and the USB block near 2841-2845: a new field; the init of the wire near the kbd_input_init
  call at 2778); src/hal/rpi4/usb_cells.h, usb_host.h, usb_worker.c, usb_enum.c (the class requests, the OUT data stage, the report dispatch, the removal hook), usb_xhci.c (the encoders), usb_boot.c (the
  status counters and the init of the tables if design 4.2 (i)); a new src/hal/rpi4/usb_kbd.c; src/hal/rpi4/CMakeLists.txt (the option, its refusals and sources, appended after the AMINDS_USB_HOST block, which
  is near R0572's lines 861-872: the same neighbourhood, to be read on the integrated tree); the root CMakeLists.txt (R0573's test block appended after R0572's, and the verify DEPENDS line); tests/
  check_uart_overrun.sh, check_input_integration.sh, check_component_observation.sh (the kbd_input group), check_usb_worker.sh and usb_worker_scan.py, r0542_frozen_view.py (the AM_CORES_USB_KBD names resolve OFF
  by the AM_CORES prefix: no patch expected), tools/check_rpi4_driver_syntax.sh and check_rpi4_boot_image.sh (the new object and the option's banner token); R0566's check_usbhid_move.sh M6 and R0568's
  check_usbh_refusals.sh and AT-3's structure check; docs/adr/0093 (new), 0034, 0068, 0079, 0086 (A4), 0090, packet_contract_rp2040_pi.md; NATIVE_USB_INPUT_MILESTONE_STATE.md; CLAUDE.md item 1's table.
  Pairwise check: DISJOINT in src/ (R0572 edits the menu, the machine, the drive model, the framebuffer and the menu driver in main.c; P4 edits the input drain, the worker and the status line's input block), and in
  main.c the hunks are at least 1,000 lines apart (R0572's last hunk before the USB block is 2290, its next 3520; P4's at 2778-2845 and 2916-2966, between them). SHARED FILES, each a textual or semantic
  coupling to be resolved by the order below: (1) the root CMakeLists.txt verify DEPENDS line (both append to the same long line: a certain merge conflict if both are cut from the same base, mechanical);
  (2) tests/check_component_observation.sh (R0572 +49 lines near the menu groups; P4 amends the kbd_input group at line 689: the second integrator re-reads), tests/r0542_frozen_view.py, tools/check_rpi4_boot_image.sh;
  (3) src/hal/rpi4/CMakeLists.txt, the neighbourhood of the AMINDS_USB_HOST block (R0572-1 sits just after it); (4) docs/adr/0086-disk-menu.md (A3 is R0572's end of file; A4 is P4's: append-only after A3, by order);
  (5) the state files and CLAUDE.md's table (both release rows). (6) SEMANTIC: R0572 makes AMINDS_USB_HOST a deny term of the shipped image's drives, so the P4 image and the shipped image differ by the drives; P4's rule-L
  reading is on a configuration the shipped image does not have (4.9, D2), and R0572's menu code is under AM_EXT_DRIVES so it does not enter P4's image.
  Neither introduces genuinely new architecture the other needs (R0572: a menu and a machine profile; P4: the wire, on a worker R0568 froze).
  The protocol's rule 3 therefore permits P4's Gates 0-2 to run beside R0572 now (they are texts: an ADR, a specification, a sitting plan).

5.3 THE INTEGRATION ORDER (rule 4: serial, in ID order, the full suite after each merge). R0572 integrates first (lower ID, and its sitting and freeze are not blocked by P4); R0573 after it. Concretely:
    (1) Gates 0-2 of R0573 now, in parallel with R0572's Gate 4.
    (2) R0573's Gate 3 is CUT FROM main AFTER R0572'S FREEZE-MERGE (RECOMMENDED), exactly as R0572's own Gate 3 was cut after R0568's and R0571's merges ("Gate 3 on main now (R0571 and R0568 both in main)",
        CLAUDE.md item 1): the shared files of 5.2 (1)-(5) then conflict for no one; the verify (35,290 PASS at R0568's freeze) is run once on the integrated tree; the ADR-0086 amendment letter is settled (A4).
        If R0572's sitting is long delayed, the alternative is to start Gate 3 on current main and merge R0572's freeze in at the next conflict-free point (as R0568 merged main in at 13b013fe); the shared files then
        conflict once, mechanically. Gate 0 recommends waiting, because Gate 3's first large items (the tests first, the fake's keyboard model) do not depend on the verify and can start on current main while
        the images are cut after the merge: no time is lost by cutting the base late if the tests are written first.
    (3) Rule L: the ADR-0086 amenders each owe their own reading (O3): R0572 on the shipped image F (its run sheet's boot 1, Spooky Town: its structure check reads DIFFERS, SC1 enter_one_cck.part.0 2800 -> 3128
        instructions, so the reading is a criterion); P4 on the USB-keyboard candidate. Neither reading substitutes for the other: the images differ (4.9).
    (4) If R0561 (held, SIMD Paths: the lazy CIA) merges first or after: it is machine-side (src/machine, ADR-0022 A1), disjoint in src/ from P4, and reads the same input events at the same boundaries; its
        interplay with the keyboard's SDR timing is guarded by the board Oracle on H (HK, section 8), not by a P4 change. It needs a rebase on main in any case.
    (5) Batching a sitting: if R0572's sitting is still pending when P4's images are ready, P4's boots may join that visit (Roadmap v2.4, "Batched with other work"); that is his choice at Gate 4.

5.4 What would make P4 wait: (a) R0568's rev-7 reader and its S2b PASS are in main (no wait); (b) the ADR-0086 letter, only for P4's final text; (c) his answer to D1 and D2 before Gate 1's text can be drafted
  (they shape the scope and the image). Nothing else.


6. THE MODEL DECISION (rule 10: made once, here)
------------------------------------------------

DECISION: Sonnet 5.5 for Gates 0 to 5 of R0573, the Gate Model Policy's default (rule 11) and Q10 a's own line ("P4, P5 and P6 run Sonnet, with Opus only if their own Gate 0 finds new architecture or state").
  Gate 0 ran on Sonnet 5.5: no deviation. The blind Gate 2 (required by A2.4's text and Manifest 6.3 for the ADR) runs on a fresh reviewer that has not seen the drafter's reasoning, as R0572's did
  ("the Gate 2 attempt 1 ran on Sonnet, blind"); its model is Sonnet by this decision.
NEW ARCHITECTURE OR NEW STATE? No, by this inventory, each element against its precedent:
  - the cross-core ring: the log ring (usb_cells.h), the same direction, the same single-writer cell rule (ADR-0075 D5, ADR-0079 D2.3), the same stlr/ldar discipline: a PROVEN PATTERN, one more cell;
  - the units on core 3: ratified in the plan since N2 a and A2.2 (3) ("run ... on core 3 under D"); portable, host-tested, unchanged; the state is the units' own struct fields;
  - SET_IDLE, SET_PROTOCOL: wLength-0 control requests through the existing control path (P3's GET_DESCRIPTOR and hub class requests are the pattern); SET_REPORT's OUT data stage: a small
    extension of the control encoders, host-proved by T-ENC-style literals against the spec (the one new mechanism, 4.6);
  - core 0's drain: the same call sites, the same loop; the source of the bytes changes; its cost is the empirical question (HK6, HK7), which a Gate 4 finding handles under rule 13's second bullet;
  - the worker rule set U3, U4, U10, U12: an AMENDMENT OF A RATIFIED TEXT to admit named functions under unchanged ELF clauses (4.2 (i) keeps U4's .rodata == 0), proposed as additions, not as a new
    class of rule; I considered whether admitting the units into the worker's range is itself "new architecture" and judged it is not (the architecture of a core-3 worker with a rule set was P3's, ratified; P4
    extends the set of functions the set names), but it is the one place this record marks as arguable. The blind Gate 2 is where that reading is tested, and the rule-14 consequence is stated in advance:
    if that reviewer finds the amendment IS a change of the rule set's contract rather than of its list, the release does not silently escalate: it returns to Gate 1 with the finding recorded, and the model
    for the redraft is the coordinator's recorded decision, not an inference made mid-Gate.
Named escalation, as R0572's: an unexplained rule-L, check_cck_structure.sh or hot-loop finding (one that ADR-0023 D-A3.8 and R0565's D-A3.1 cannot explain) goes, alone, to the gate-deep-investigation
  subagent (Fable), the reason recorded (rule 13, second bullet). Nothing else escalates.


7. RISKS (ranked; each with its detector)
-----------------------------------------

R1  Rule L: core 0 has no margin to spare ("up to 103.8 % of a line on Spooky Town before R0559"; Roadmap v2.4 section 9B) and P4 changes core 0's per-line code. Detectors: check_cck_structure.sh
    --verify (structure), the strict ELF comparison, boot S3a-1 (Spooky Town, rule L in every window, throttled 0), boot S3a-3 (the probe's drain slot). R-DM-PROBE-L: never read rule L on the probe image.
R2  The OUT data stage through the TT on the VL805 (HK2): first FS control write behind the internal hub. A failure is a logged cc; the LED is cosmetic; it must not disturb the keyboard's reports
    (a control error on a slot's ep0 does not halt its interrupt pipes: the worker's recovery treats them independently; Gate 3 injects it).
R3  The receiver 3151:4011 is not the keyboard of a boot-protocol world: its if0 may need the protocol set to behave, or may not relay LED reports over its radio (HK2, HK3). The sitting needs his statement
    "tastiera accesa, associata e usata: si/no" as S2b had; a wired boot keyboard in the other socket is an acceptable second device if he has one (the sheet says so; no question).
R4  A stuck key from a lost or dropped report with SET_IDLE(0) (4.5): backpressure plus STATUS detached on removal; injected at the unit and the wire (F7, F11).
R5  The worker rule set's amendment (4.2) and the stack bound U12 with the units' frames: the ELF checker and its self-test mutants; HK5 (stk= at S3a).
R6  Lifting R0568-4 and -6 for the option (4.9): the hash image with core 3 live; the Oracle is independent of wall-clock by construction (line-granular, ADR-0070), so a PASS is informative either way; a
    FAIL is a P4 finding (the instrument, not the machine: the board hash uses UART TX heavily, bh_drain).
R7  The merge with R0572 (5.2): mechanical; the schedule is the protection.
R8  R-USB-KBD-LOCKRESET and R-USB-KBD-MULTI (1.4, 4.8 (d)): visible, pre-existing, registered, not fixed.
R9  Two sittings of S3's kind needed if P5 is not merged (question D1): stated.


8. THE SITTING PLAN AND THE FAILURE MODES (so that Gate 3 injects every foreseen failure on the PC before an image is delivered: his rule of 2026-11-25)
--------------------------------------------------------------------------------------------------------------------------------------------------------

8.1 What the PC decides (so the board is asked only for the rest). On the host, before any image: the ring (wrap, full, empty, one frame at a time, the 16-byte bound, ordering under a scripted second thread
  or a two-phase model); the wire against the UART path on recorded frame streams (T-WIRE: the same bytes through am_input_bridge_byte directly and through ring + kbd_input_poll's wire body must yield identical
  events, counters and, with the port, identical records; frames from am_packetizer for scripted HID report sequences are the golden); the glue against the fake xHCI of R0568 (fake_xhc_u.c, fake_dev_u.c:
  a keyboard device model with scripted boot reports; the class requests' acceptance, STALL and timeout; the OUT data stage's TRB literals; the removal; the DEAD hook); the keyboard's six units' existing
  tests; the amended ELF checks with their self-test mutants; the build identity with the option OFF (T-ID, as R0568's AT-2); mutants over the new code (the project's K-series style).
  What only the board knows: the three devices' real behaviour (HK1-HK4, HK8), the LED lighting (HK2), the drain's cost (HK6), rule L (HK7), the Oracle with typed input (HK10), hot-plug in the human sense.

8.2 The boots (minimum, his rule; a table in his form at Gate 1/3): the keyboard in a Pi socket, the Pico plugged and idle, nothing else in the Pi's sockets for a keyboard-only R0573 (with D1 b or c the mouse
  and joystick are added to the same boots).
   | boot | kernel (folder) | log name | to verify |
   | 1 | r0573-s3a-f (the candidate: AMINDS_USB_HOST + AMINDS_USB_KBD, menu on, drives off, the shipped configuration otherwise) | r0573_s3a_f.log | Spooky Town in DF0: rule L in every window (lead_min_us >= -5,000, throttled 0); a few keys pressed during the demo; then F12 opens the menu and a swap to Workbench 1.3 is made from it (the acceptance's F12 row); on Workbench: type in a Shell; Caps Lock twice (guest lock and LED agree); the reset combo (the machine resets and boots the swapped disk); unplug the keyboard with a key held, replug it (no stuck key; LED restored); his answers: "tastiera accesa, associata e usata si/no", "il LED segue si/no", "demo come sempre si/no" |
   | 2 | r0573-s3a-h (the hash image + USB_KBD; needs R0568-4 lifted for the option) | r0573_s3a_h.log | Workbench 1.3, typed text, no reset combo, no swap (the hash image refuses swaps); board_compare PASS and the [BI] records replayed on the host (the Oracle with typed input through the wire) |
   | 3 | r0573-s3a-p (the core-0 probe + USB_KBD; needs R0568-6 lifted for the option) | r0573_s3a_p.log | Spooky Town; the probe's "drain" slot compared with R0562's UART figure; no rule-L criterion on this image (R-DM-PROBE-L) |
  Three boots, one visit. The merge of boots 1 (Spooky Town then a swap to Workbench) is a choice to keep them to three; its price is that a failed swap loses the Workbench rows of that boot (they repeat only if they
  fail: "FAIL = valid and failed: not repeated to see if it passes"). Contingency: a corrective release and a repeat, not planned. If R0572's sitting has not been held when P4's images are ready, the three boots may join it (5.3 (5)).
  A reader, tests/target/read_s3a.py (R0573's own), prints per boot "PASS", "FAIL (cause)" or "INVALID (cause)" with the criteria written before the sitting; each cause injected on the PC (rule 3 of R0572's run sheet, "docs/gate3/rule3_injections.txt, 62 of 62").

8.3 The stage counters (so that a sitting that fails diagnoses itself; names proposed): core 3: kb_rep (keyboard reports taken), kb_edge (edges the unit emitted), kb_fr (frames written), kb_drop (frames dropped on a full
  ring), kb_cls (class requests: ok, stall, fail), kb_led (SET_REPORT: sent, ok, stall, fail, last bit); core 0: wire_rd (bytes drained) beside the bridge's existing kbd_packets, kbd_bad_sync, kbd_bad_frame, kbd_seq_gaps,
  kbd_present, kbd_host, in_refused, dm_orphan. Identities the reader checks: 5*kb_fr = wire bytes written; wire_rd + in-flight = written; kbd_packets = kb_fr - kb_drop (+ in flight); kbd_bad_frame = 0 and kbd_seq_gaps = 0 on a
  healthy run (an in-memory link has neither).

8.4 Every foreseen failure, with its injection and the signature that separates it from its neighbours (Gate 3 injects each on the PC; items NOT separable are declared in advance):
  F1  no boot keyboard enumerated (ifx record, no kb record): injection: a fake keyboard with class 3/0/0; signature: ifx present, kb_rep 0, kb_cls 0, kbd_present false.
  F2  SET_IDLE STALL: injection: fake STALL; signature: kb_cls stall 1 for idle, the interface still driven, reports decoded; not an error.
  F3  SET_PROTOCOL STALL: signature: "kbd skip proto" record, kb_rep 0 for that interface (its reports counted in xfer but not decoded), kbd_present false.
  F4  SET_PROTOCOL times out or fails behind the TT: the control path's retry and abandon (spec 6.6 E14's pattern): signature: err records with the step, the device abandoned, "gone", then re-enumerated or not; kb_cls fail.
  F5  a report of the wrong length (not 8): signature: kb_short counted, no frame; distinct from F3 by kb_cls ok.
  F6  ErrorRollOver (usage 1 in all six slots): the unit's rule (am_hid_report.c:145-160, the rollover comment and rule); injection: a scripted report; signature: edges unchanged, no frame; the reader's count equals the unit test's.
  F7  the ring full: injection: core 0 not draining; signature: kb_drop > 0, then kbd_seq_gaps > 0 and the bridge's release-all; distinct from F9 by the drain counter and from F8 by bad_frame 0.
  F8  a torn or corrupt frame on the wire (tail published before the bytes): injection: the model's reorder; signature: kbd_bad_frame or bad_sync > 0 with kb_drop 0 (the producer's and consumer's counts disagree).
  F9  the drain not running (a USB image whose kbd_input_poll still reads UART0, or a build without the wire body): signature: kb_fr grows, wire_rd 0, then F7; check: an ELF check that the USB_KBD image's kbd_input_poll
      does not reference uart0_getc_nb and does reference the wire's cell; and the reverse for the UART image.
  F10 core 3 DEAD mid-typing: injection: the fake's HSE or a guard; signature: DEAD record with its why, a STATUS detached frame written, the bridge's release-all, keys stop, the machine runs.
  F11 the keyboard unplugged with a key held: injection: the fake's disconnect during a held key; signature: gone (detach), kb_fr + 1 STATUS, the bridge's BREAK for the held code, the guest's key up; no orphan (dm_orphan 0).
  F12 the keyboard unplugged during SET_REPORT: injection: disconnect between the Setup and Status stages; signature: the removal path's records first; kb_led fail or none; no op left pending on a freed slot
      (the job purge, usb_worker.c:121-146, G3-F7's pattern).
  F13 SET_REPORT STALL (a device without a LED): signature: kb_led stall 1, not retried, lock logic unaffected (guest lock still follows the unit).
  F14 SET_REPORT acknowledged but the LED does not light (the device or its receiver ignores it): NOT SEPARABLE from success in the log by design; his "il LED segue si/no" decides, declared in advance in the run sheet.
  F15 two keyboards: the interleaved diff of a shared am_hid_report_t (4.8 (d)): injection: two fake keyboards; signature: spurious edges; PRE-EXISTING, shown, registered (R-USB-KBD-MULTI), not fixed.
  F16 first report after mount holding a key (the unit's have_previous rule: a MAKE for every key held, am_hid_report.c:161-187) and an F12 held at mount (ADR-0086 D1.3 (R2-10 (f)): one MENU): injection: scripted.
  F17 Caps Lock: press, release, press, release: MAKE $62, nothing, BREAK $62, nothing; the LED sent on each change; at attach the LED is re-sent with the current lock; injection: scripted with and without an in-flight request (coalescing).
  F18 the reset combo: Ctrl + LAmiga + RAmiga: one RESET frame (reset_sent), released and re-pressed: another; with the menu open: the menu closes first (sink_reset); injection through the wire.
  F19 F12: a HOST frame, no key; the menu opens; keys withheld; the close pushes the lock's difference; dm_orphan 0 and dm_withheld counts; injection through the wire into the existing host tests (T-FILTER's technique).
  F20 the report buffer re-armed before the copy (4.7): injection: the fake completes the next report immediately after the re-arm; the unit sees the second report's bytes twice or the first lost; a mutant on the order is killed.
  F21 stale cache on the report (a read without the invalidate): injection: R0568's non-coherent fake; a mutant removing the civac is killed.
  F22 the OUT data stage's data stale or wrong (a DMA buffer not cleaned, or IDT misset): injection: the non-coherent fake and the TRB literals; the LED byte equals 0x02 or 0x00 exactly.
  F23 core 0's per-call bound: a flood of frames from a faulty producer: the loop does not exceed 16 bytes per call; the status line shows the backlog (wire_rd lags kb_fr).
  F24 the option OFF: every default image byte-identical to the base (F, H, bootstrap, probe, the USB-host image), cmp, ELF and image (T-ID); no default ELF holds a wire symbol.
  F25 the hash image with USB_KBD: a record equality: the [BI] lines of a typed run equal the host replay's (HK10); a wrong record is the instrument's finding.
  F26 the wire and the UART in one image (A5): refused by the build (a refusal R0573-n); injection: both options on; the build fails with the fix named.
  F27 power or cable lost during a boot, capture started late, wrong folder: BOOT-NOT-COMPLETED, CAPTURE-LATE and a wrong banner/sha: classes declared INVALID or NOT SEPARABLE as R0572's run sheet declares them (its "NON SEPARABILE" list).
  The expected hypotheses read at S3a (docs/gate0 does not number them for the ADR; working names HK1-HK10):
    HK1 SET_IDLE and SET_PROTOCOL(boot) on the receiver's if0 complete or STALL harmlessly through the TT;  HK2 the OUT data stage of SET_REPORT completes through the TT and the LED lights (or the device ignores it: F14);
    HK3 if0's reports after SET_PROTOCOL(boot) are 8 bytes in the boot layout;  HK4 with idle 0 the keyboard reports only on change (S2b's 138 reports in 495 s are consistent: [INF]) and no key sticks in 30 s of typing and a hot-plug;
    HK5 the units' stack and time on core 3 fit U12 and the poll;  HK6 core 0's drain with the wire costs no more than the UART's (probe "drain" slot) [INF];  HK7 rule L holds with USB on and a keyboard attached on Spooky Town (S2b: 99 windows, information);
    HK8 the receiver delivers every press and release when awake;  HK9 hot-plug releases keys;  HK10 the Oracle on H with typed input PASSES and the replay equals the [BI] record.


9. THE QUESTIONS FOR FRANCESCO: docs/gate0/domande.md (Italian). D1: whether P5 merges into P4 (and how). D2: whether R0573's USB image carries DF1-DF3 (the pair R-XD-USBXD) or P6 plans it. Everything else (the ring's size and
  overflow rule, SET_IDLE's value, the order of the class requests, the wire's cell, the amendment of the worker rule set, the option's name, the boots) is the session's choice under "ok avvia automaticamente e non
  chiedermi conferma", written into the ADR as [CONV] and ratified by him with the ADR, before any code.


10. THE PROTOCOL'S CHECKLISTS, AS APPLIED (docs/guides/GATE0_RESEARCH_PROTOCOL.md)
---------------------------------------------------------------------------------

Family A (completeness):
  A-i   the sweep of every register/signal name and alias across the ENTIRE AHRM corpus: 1.1 (the command and the count 54); not filtered by chapter. The USB specifications: HID 1.11's text layer was searched for
        Set_Protocol, Set_Idle, Set_Report, boot, LED, Caps (every hit read: lines 547, 1604, 1618, 2561-2788, 3136-3148, 3686-3770, 3848 of the text layer); HUT 1.7's for Caps Lock, F12, ErrorRollOver, LED page; xHCI's
        for Data Stage TRB, IDT, TRT, DIR (lines 2530, 2704, 3449-3481, 8974-9128, 19741-19990). The R0568 and R0572 trees: git diff --stat (5.2).
  A-ii  every node returned is listed with a disposition (1.1); none "not read".
  A-iii no completeness claim of the "fetched complete" kind is made. The only claims of the kind: "54 nodes" (the command is shown) and "745 node files" (ls | wc).
  A-iv  page counts: HID 1.11 has 97 pages (ADR-0088 S1's pin note); the text layer carries every page marker read; the figure pages are not images the claims rest on; the AHRM's figure nodes are named (1.5).
  A-iv-quater: 1.5 lists the one figure node reached (node02E8, Figure 8-10) and names Figure 8-11; their images do not exist in the cache; no claim rests on them.
  A-v   "the sources do not state X" is always followed by what they do state adjacent to it: 1.4 (the A500's reset), 2.5 (the output report length, the LED of a wireless keyboard).
Family B (weighting):
  B-i   single-source claims and what was checked against them: K6 (Caps Lock) by node0175 AND node0177's "Caps Lock LED is shut off" AND the project's own unit am_kbd_state.c (R0424, host-tested); H1-H7 by the specification text itself and,
        for SET_IDLE and SET_PROTOCOL, by the observed TinyUSB behaviour as a baseline only (2.6); the OUT data stage's TRB bits by xHCI Table 4-7 AND the field tables 6-26 and 6-27-6-29 AND the encoders' current code (X3).
  B-ii  where sources differ: HID 1.11 H2 (default 500 ms) against TinyUSB's idle 0 (4.5): the winner for "what the host should do" is the specification's own text; TinyUSB shows what today's path does, which is the
        project's compatibility target (Roadmap objective A2/A6), and the choice is recorded with both and the cost.
  B-iii no count is used as a resolution; no source is an abstention counted as a vote.
  B-iv  no recorded outlier is followed: the one outlier on record, node0179's exclusion of the A500, is respected, not followed (1.4).

Findings of this Gate 0 that Gate 1 and the coordinator need (none is BLOCKING for Gate 0 itself):
  G1  R0572-1 and R-XD-USBXD shape the P4 image (4.9): question D2.
  G2  ADR-0090 D4's U3, U4 and U10 do not admit the portable units as written (4.2): an amendment of a ratified rule set; two designs, one recommended; goes to the blind Gate 2.
  G3  P3's control path has no OUT data stage (X3): SET_REPORT is a new, small mechanism.
  G4  R0568-4 and -6 must be lifted for the option for the acceptance's hash and probe rows to be read at P4 (4.9).
  G5  The lock survives the reset combo today and the LED will make it visible (1.4): registered, not fixed.
  G6  The ADR-0086 letter is A4 only if R0572 lands first (O4): the integration order is part of the text.
  G7  If P5 does not merge, the milestone has one more sitting than the Roadmap's S3 (D1).
  G8  Today's RP2040 path sets idle 0 and boot protocol in the TinyUSB of the SDK on this machine ([EXT], 2.6); the flashed firmware's tree is not provable (R-DM-FWHASH): P4's SET_IDLE(0) is a convention with a reason, not a claim of equality.
  G9  A stale citation in code comments, found while reading X3: usb_host.h:161 and :166 and usb_xhci.c:154 cite "Table 6-26, p.441" for the Setup Stage TRB's IDT bit, Transfer Type and length; in the pinned
      text layer (868295.txt, whose page markers equal the document's printed page numbers: "=====PAGE 193=====" carries the page header "193") Table 6-26 is at p.431 (bits 0-8) and p.432 (bits 17:16).
      The bit values the code uses are right (checked against the table text: IDT bit 6, TRT 17:16 with 0 none, 2 OUT, 3 IN); only the page number in the comments is wrong. A comment-only correction for Gate 3,
      where the encoders are edited anyway (T-ENC-U's goldens carry the values, not the pages).
