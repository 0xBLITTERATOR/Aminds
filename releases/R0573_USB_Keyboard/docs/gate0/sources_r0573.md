R0573 GATE 0 - SOURCES READ, THEIR PINS, AND WHAT EACH CARRIES
==============================================================

Date 2026-11-26. Local copies stay OUTSIDE the repository (ADR-0088 S7), under /home/francesco/aminds-build/ref-notes-usb/ and the AHRM cache named below. Only short attributed
extracts are in docs/gate0_research.md. Hashes: those ADR-0088 S1 pins; the two this session RECOMPUTED are marked. Grades: ADR-0088 (S1 primary, S2 hypothesis-grade implementations, S3 vendor
secondary), Manifest 4.3.1 (Authorized Technical Ground Truth), "[REPO]" this repository. "Carries" = the claims the record rests on it for; nothing is cited for a claim it does not carry.

1. AUTHORIZED TECHNICAL GROUND TRUTH (Manifest 4.3.1)

1.1 Amiga Hardware Reference Manual, 3rd edition (ISBN 0-201-56776-8), ADCD 2.1 HTML cache at /home/francesco/ahrm_adcd21 (745 node*.html files, ISO-8859-1; the project's earlier
    records call the same cache "ahrm_full", 745 nodes). Not hashed here (a directory); the sweep, its count and every node's disposition are in gate0_research.md 1.1. Searched with
    LC_ALL=C /bin/grep -a (Gate 0 protocol A-iv-bis); contexts printed by separate commands (A-iv-quinquies). Nodes read in full for this record and what they carry:
      node0172  Appendix G opener: KCLK/KDAT, open collector, pull-ups                              node0173  G / Keyboard Communications: handshake, 85 us, rotation, 60 us per bit
      node0174  G / Keycodes: the 7-bit code and the flag, worked example                           node0175  G / Caps Lock Key (whole text)
      node0176  G / Out-of-Sync Condition: 143 ms, $F9                                              node0177  G / Power-Up Sequence: plug before or after power-up; $FD..$FE; the LED shut off
      node0178  G / Reset Warning: "some A1000 and A2000 keyboards"                                  node0179  G / Hard Reset: "Valid for all keyboards except the Amiga 500"
      node017A  G / Matrix Table (consulted)                                                          node017B  G / Special Codes
      node0197  8 / The Keyboard: KDAT to SP, KCLK to CNT                                              node0198  8 / How the Keyboard Data is Received: handshake >= 85 us, 10-keycode buffer
      node0199  8 / Type of Data Received: keycodes, up = down + $80                                  node019A, node019B, node019C, node019D  8 / RAW Keycodes 00-3F, 40-5F, 60-67, F0-FF
      node019E  8 / Limitations Of The Keyboard (consulted)                                           node0117, node014A, node013E-node0147  port signals and the 8520 serial shift register (consulted; CIA-A side frozen at R0419/R0420)
      node00F7  E / Keyboard connector (consulted)                                                    node0171, node0196, node019F, node0240  reached by links (not keyboard content)
    Figures: node02E8 (Figure 8-10, "The Amiga 1000 Keyboard") is reached from node019A; its GIF is not in the cache; Figure 8-11 is named in node019A and node01AD. No claim rests on either.

2. PRIMARY SOURCES (ADR-0088 S1)

2.1 HID 1.11 - Device Class Definition for Human Interface Devices (HID), Firmware Specification, Version 1.11 (6/27/01), usb.org. sha256 206272dacaf01ff34beda038b8ed59abbb02f028394896345c393bc026795d36
    (RECOMPUTED this session on ref-notes-usb/web/specs/hid1_11.pdf: equal to ADR-0088 S1's). Text layer ref-notes-usb/spectxt/hid1_11.pdf.txt (page markers "=====PAGE n=====" are PDF indexes).
    Carries: Set_Protocol (7.2.6, PDF p.64: bmRequestType 00100001b, wValue 0 boot / 1 report, "should set the desired protocol whenever initializing a device"); Set_Idle (7.2.4, PDF p.62-63:
    wValue duration and report ID, 0 = indefinite, 4 ms units, the 500 ms keyboard default); Set_Report (7.2.2, PDF p.62) and Get_Report's wValue encoding (7.2.1, PDF p.61: report type in the high byte,
    02 = Output); Appendix B (PDF p.69-70: the boot keyboard's 8-byte input report and 1-byte output report, bit 1 CAPS LOCK, "absolute output items"); Appendix C (PDF p.72: LED synchronisation is the
    host's; repeat is the host's); Appendix F.3 (PDF p.84: boot keyboard requirements, the LED rule, ErrorRollOver, Set_Idle and Set_Protocol support); F.4 and F.5 (PDF p.85: Set_Protocol after
    configuration). Does NOT carry: any timing of an LED update; whether a wireless receiver relays an LED report; the length of a Set_Report that is not 1 byte.

2.2 HID Usage Tables 1.7 (2026-01-27), usb.org. sha256 65e85bd8cb146a7ee5c905bf5ab0a12a6d6925d1c866bad609a772fbdfeb8df5 (RECOMPUTED on ref-notes-usb/web/specs/hut1_7.pdf: equal to ADR-0088 S1's).
    Text layer ref-notes-usb/spectxt/hut1_7.pdf.txt. Carries: Keyboard/Keypad page 0x07 (PDF p.91): ErrorRollOver 0x01, Caps Lock 0x39 (footnote 6: "Implemented as a non-locking key; sent as member of
    an array."), F12 0x45, Application 0x65, Locking Caps Lock 0x82 (footnote 12); LED page 0x08 (PDF p.98, p.101): Caps Lock usage 0x02, OOC. Does NOT carry: the Amiga mapping (the project's am_keymap).

2.3 xHCI 1.2c - Intel 868295, October 2025. sha256 0b06318005c3e0c8b896f2a002c2a3c78426b5fdacac4ad1cc02ffec15835190 (as pinned by ADR-0088 S1). Text layer ref-notes-usb/spectxt/868295.txt. Carries (PDF
    p.193, p.431-434): Table 4-7 (the control transfer's TRT, DIR and the status stage by direction and wLength), the Setup Stage TRB's TRT field (Table 6-26: 0 none, 2 OUT, 3 IN), the Data Stage TRB
    (6.4.1.2.2: DIR bit 16, IDT bit 6 and its rules). Does NOT carry: the VL805's behaviour; the TT's behaviour on a control OUT through the controller (hypothesis HK2).

2.4 USB 2.0 - usb.org package usb_20_20250603.zip; usb_20.pdf d39698a3...; package sha256 5fe9c53c04033818af396e8852b3acbca5c3a76ba92fab549fd81cd0ea7b3692 (as pinned by ADR-0088 S1). Text layer
    ref-notes-usb/r0566-sources/usb_20.txt. Carries: 8.5.3 Control Transfers (PDF p.253-254: Setup, optional Data, Status stages); Table 9-2 (PDF p.276: bmRequestType bits, type Class = 1, recipient
    Interface = 1; "the Direction bit is ignored if the wLength field is zero"). Chapter 11 and the hub/TT facts are R0568's (read there; not re-read here).

3. PROJECT RECORDS READ (the authorities, in order; Manifest 11.1)

3.1 Manifest v2.2 (read through CLAUDE.md's and the state file's pointers: 4.3.1, 6.3, 6.4, 6.5, 7.2, 4.4, 13.5, 17.3). Roadmap v2.4 section 9B "Native USB Input" (the P4 row, "The RP2040", "Core 3",
    "The board plan", "Acceptance", "ADR-0034 Amendment A2", "The model policy"). NATIVE_USB_INPUT_MILESTONE_STATE.md (ledger P4, register). docs/guides/GATE0_RESEARCH_PROTOCOL.md and
    CONCURRENT_RELEASE_PROTOCOL.md (rules 3, 4, 10-15).
3.2 ADRs: ADR-0034 (D1-D5, A1, A2 with A2.2, A2.3, A2.4, A2.6), ADR-0068 and ADR-0070 (via 0034 A2.4 and the checks), ADR-0086 (D1-D3 as ratified; A3 as placed on r0572-gate0, its status paragraph
    and alternatives), ADR-0088 (S1-S3), ADR-0089 (via the register), ADR-0090 (D2, D4 U1-U12, D6, D11, D12, D14, the register and the A2 register rows), ADR-0091 and ADR-0092 (only through R0572's
    refusal R0572-1). docs/adr/packet_contract_rp2040_pi.md (named by A2.4; the frozen 5-byte frame).
3.3 Records: releases/R0568_USB_Enumeration (R0568_USB_Enumeration.md, docs/gate0_research.md for the shape, docs/gate0/{domande,sitting_plan,sources_r0568}.md, docs/gate4/{s2b_record,
    s2b_usbh_records}.txt, docs/gate5_freeze.md); releases/R0419_CIA_A_Serial_Shift/docs/research_keyboard_serial_ground_truth.md (the node dispositions it made); docs/research/usb_native/ (findings A2,
    A4, A5, A6, A8; ev_spec_extracts E5, E6; sources S-HID, S-HUT, S-TUSB); R0572's branch r0572-gate0 (git show origin/r0572-gate0:..., git diff origin/main...origin/r0572-gate0): the
    declared regions, the CMake blocks, ADR-0086 A3, docs/gate4/run_sheet.txt.
3.4 Code read at 309cece5: src/hal/am_input_bridge.c, src/hal/rpi4/{kbd_input.c, kbd_input.h, main.c (the named ranges), usb_cells.h, usb_worker.c, usb_enum.c, usb_xhci.c, usb_host.h, usb_boot.h,
    core0_probe.c, uart0.c}, src/hal/usbhid/*, include/aminds/am_packet.h, firmware/rp2040/src/main.c, firmware/rp2040/CMakeLists.txt, tests/check_uart_overrun.sh.

4. HYPOTHESIS-GRADE AND EXTERNAL (used ONLY as stated)

4.1 TinyUSB 0.18.0 as shipped in the Pico SDK at /home/francesco/pico/pico-sdk/lib/tinyusb (version macro at src/tusb_option.h:33-35; its commit was not determined: git describe and git rev-parse there returned nothing). ADR-0088: S-TUSB is NOT ADMITTED as a source for the Pi stack. Used here ONLY to state what the RP2040 path does today: src/class/hid/hid_host.c:536-600 sends SET_IDLE
    (idle rate 0) to every HID interface, then SET_PROTOCOL(boot) to a boot-subclass interface, accepts a STALL to either, then requests the report descriptor. Whether the flashed firmware was built from
    this tree is not provable (R-DM-FWHASH). NO design decision rests on it alone: SET_IDLE and SET_PROTOCOL rest on HID 1.11 (2.1).
4.2 Circle, Linux, U-Boot, WinUAE, vAmiga, Emu68, DiagROM: NOT CONSULTED at this Gate 0 (no subject of theirs; ADR-0088 S2's admitted subjects are PCIe, the tag and the VL805 quirks, none of which is P4's).

5. NOT FOUND, NOT ASSUMED
- A primary source for how an A500 keyboard behaves at a machine reset (AHRM node0178, node0179 exclude it); a source for whether the VL805 behind its TT carries a control OUT; a source for whether a 2.4 GHz
  receiver relays an LED output report. Each is a hypothesis to read on the board (HK2) or a registered gap (R-USB-KBD-LOCKRESET).
