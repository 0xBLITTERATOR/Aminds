R0574 GATE 0 - SOURCES READ, THEIR PINS, AND WHAT EACH CARRIES
==============================================================

Date 2026-11-26. Local copies stay OUTSIDE the repository (ADR-0088 S7): /home/francesco/aminds-build/ref-notes-usb/ and the AHRM cache /home/francesco/ahrm_adcd21. Nothing is cited for a claim it does not carry.
Searched with LC_ALL=C /bin/grep -a; page markers "=====PAGE n=====" of the text layers are PDF indexes.

1. AUTHORIZED TECHNICAL GROUND TRUTH (Manifest 4.3.1)
1.1 AHRM 3rd edition, ADCD 2.1 HTML cache, 748 files (745 node*.html). The sweep (patterns and counts) and EVERY one of the 55 hit nodes' disposition: gate0_research.md 1.1-1.2.
    Read in full for this record: node017D (Table 8-1), node017E, node017F (quadrature; count direction), node0180, node0181, node0182 (mouse buttons), node0183 (digital joystick), node018B (POTGO Table 8-4),
    node0038 (JOY0DAT/JOY1DAT), node003B (POTGO/POTGOR), node010A (mouse/trackball: y and x increments), node010B (joystick), node010C (fire buttons; the prose dissent), node012E (CIAA map), node0109, node0039,
    node003A, node0184, node0186, node0189. Carries: the pin table, the register bit layouts, the count directions, the active-low rules, the fire-button bits. Does NOT carry: which port a mouse belongs in (the project's
    AM_PTR_PORT/AM_SW_PORT is a declared convention); the second joystick button's timing; any statement about USB.
    Figures: not re-opened; Figure 8-3 (R0418) and Figure E-1 (R0471) were decoded in earlier records and no claim here rests on a figure.

2. PRIMARY SOURCES (ADR-0088 S1)
2.1 HID 1.11 (6/27/01), sha256 206272dacaf01ff34beda038b8ed59abbb02f028394896345c393bc026795d36 (RECOMPUTED this session on ref-notes-usb/web/specs/hid1_11.pdf: equal to ADR-0088 S1's). Text layer spectxt/hid1_11.pdf.txt.
    Carries: 6.2.2.2 short items (PDF p.36: bSize 0/1/2/3 = 0/1/2/4 bytes; bType Main/Global/Local); 6.2.2.5's null-state text (text layer lines 1515-1525, PDF p.41); report packing on bit boundaries and the Report ID
    prefix (8.1, PDF p.65); 7.2.6 Set_Protocol (PDF p.64: "all devices default to report protocol", "should set the desired protocol whenever initializing"); Appendix B.2 the boot mouse descriptor and report table
    (PDF p.71); Appendix F.5 (PDF p.85: "By default, the device comes up in non-boot mode"); Appendix G (PDF p.78: Set_Protocol "Required" for a Boot Mouse). Appendix D.1 "Example Joystick Descriptor" (text layer
    line 3195) is NAMED as a test input and was NOT read in detail at this Gate 0. Does NOT carry: a mouse's resolution; which boot-mouse button is "left"; a hat's value-to-direction origin; why a device re-enumerates.
2.2 HID Usage Tables 1.7 (2026-01-27), sha256 65e85bd8cb146a7ee5c905bf5ab0a12a6d6925d1c866bad609a772fbdfeb8df5 (RECOMPUTED, equal to ADR-0088 S1's). Carries: Generic Desktop page Table 4.1 (PDF p.33: Pointer 0x01, Mouse 0x02,
    Joystick 0x04, Gamepad 0x05, X 0x30, Y 0x31, Z 0x32, Rz 0x35, Hat Switch 0x39); 4.2 (PDF p.39: X increases left to right, Y increases far to near); 4.3 Hat Switch (PDF p.40: a variable with a NULL state);
    Joystick and Gamepad definitions (PDF p.37); Simulation Controls page 0x02, Accelerator 0xC4 and Brake 0xC5 (text layer lines 2046-2047); Button page 0x09 (contents). Does NOT carry: the hat's origin; the Amiga mapping.
2.3 USB 2.0 (usb_20_20250603.zip as pinned by ADR-0088 S1; text layer ref-notes-usb/r0566-sources/usb_20.txt). Carries: 5.7.3 interrupt packet size (lines 2945-2954: payload at most wMaxPacketSize, FS up to 64, LS up to 8,
    no padding required). Chapters 9 and 11 are R0568's. Does NOT carry: whether a device may split a report over several packets.
2.4 xHCI 1.2c: not re-read (no P5 subject; the TRB forms are R0568's and R0573's).

3. PROJECT RECORDS READ (Manifest 11.1 order)
3.1 CLAUDE.md; NATIVE_USB_INPUT_MILESTONE_STATE.md; docs/guides/GATE0_RESEARCH_PROTOCOL.md; CONCURRENT_RELEASE_PROTOCOL.md (rules 3, 4, 10-14).
3.2 ADRs: ADR-0034 (A1.2 items 2, 5, 7, 9-18; A2.2, A2.4), docs/adr/packet_contract_rp2040_pi.md (listed, not re-read), ADR-0090 (D4 U1-U12 as quoted at lines 300-360 of the file; A2.1 rule 2 and U7 through usb_enum.c),
    ADR-0033 (through the ports comments), ADR-0088 (grades), ADR-0093 draft 5 and ADR-0090 A3 draft 5 (on origin/r0573-gate0; the lines named in the record).
3.3 Records: releases/R0568_USB_Enumeration/docs/gate4/{s2b_record.md, s2b_usbh_records.txt}, gate5_freeze.md (greps); releases/R0472_Joystick_Delivery_Path/docs/{research_gate0, gate4_diag1, gate4_diag2,
    gate4_sitting1..3}.md; releases/R0471_Mouse_Delivery_Path/docs/research_gate0.md (the port-bit resolution, by greps and the cited lines); R0573 on origin/r0573-gate0: R0573_USB_Keyboard.md,
    docs/gate0_research.md, docs/gate0/{domande,risposte,sources_r0573}.md, specs/usb_keyboard.md sections 4, 5, 6, 9, 10, 16, 17 (the rest, sections 7, 8, 11-15, 18-20 NOT read: they are the LED, F12, identity checks and
    register, no P5 subject). The R0573 gate1/gate2 folders were NOT read beyond what the spec and the Release Document restate.
3.4 Code read at c9c4d50d: firmware/rp2040/src/main.c (60-524), src/hal/usbhid/{am_mouse_report, am_pad_report, am_hid_descriptor (header and greps), am_pad_quirk}.{h,c}, include/aminds/{am_packet.h,
    am_pointing_model.h}, src/machine/am_pointing_model.c (the port and fire parts), src/hal/rpi4/kbd_input.c (60-140), usb_enum.c (300-330, 555-580, 860-990, 1215-1275), usb_host.h (the pipe, slot and constants).

4. HYPOTHESIS-GRADE AND EXTERNAL
4.1 TinyUSB as described by R0573 G0 2.6 and the repo's own comments (hid_host.c:536-600; main.c's header): [EXT], used only to say what the RP2040 does today; no P5 decision rests on it alone.
4.2 Circle, Linux, U-Boot, WinUAE, vAmiga, Emu68: NOT CONSULTED. A fetch of a public usb.ids for 0738:2217 returned HTTP 404: nothing read.

5. NOT FOUND, NOT ASSUMED
- The 0738:2217 report descriptor (only length 49 and sum 0x9a8 are on record); why the Competition Pro changes identity; a primary source for the hat's value-to-direction origin; a primary source for a mouse's
  resolution; whether a report-protocol mouse report equals the boot layout without SET_PROTOCOL; whether the joystick's A1.2 duties are owed (they are the pointing device's today).
