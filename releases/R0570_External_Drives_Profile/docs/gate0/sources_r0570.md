R0570 Gate 0 - SOURCE EXTRACTS AND THE SWEEP (2026-11-24)

Every quotation below is verbatim from the file named, opened in this session.
The AHRM corpus is the project's local ADCD 2.1 rendering, /home/francesco/ahrm_adcd21/
(admitted 2026-09-21; the corpus every earlier Gate 0 record cites by node number),
read in its txt/ rendering. It is outside the repository; nothing of it is copied
here beyond the quoted lines. The 2026-11-16 extracts this release builds on are in
docs/research/osd_drives/sources_ground_truth.txt (sections A1-A6, B, C) and are not
repeated; only what this release adds is below.

======================================================================
1. THE SWEEP (GATE0_RESEARCH_PROTOCOL Family A, rule A-i: every name searched across
   the whole corpus, every hit read). Command: grep -l -i <pattern> txt/*.txt
======================================================================
  pattern            hits (node)                                              disposition
  'activity light'   018F                                                     USED (2.1)
  '\bLED\b'          00EE 0114 0117 012E 014A 0175 0177 019D 0272             0114 USED (2.2); 00EE,
                                                                              0117, 012E, 014A: the
                                                                              POWER LED on CIA-A PA1,
                                                                              not a drive light (2.3);
                                                                              0175, 0177, 019D: the
                                                                              keyboard's Caps Lock
                                                                              LED; 0272: index page
  'MTR'              0110 0111 0117 012E 014A 01A9 01AA 00FB 0114 01AB        all read; 0110, 0111,
                                                                              01AA, 01AB, 00FB in the
                                                                              2026-11-16 extracts;
                                                                              0114 USED (2.2); 0117,
                                                                              012E, 014A: the CIA-B
                                                                              PB7 bit table; 01A9:
                                                                              the class key
  'MOTOR'            0003 0004 0006 0110 0111 0117 018C 018E 018F 01AA 01AB   all read; 0004, 01FC,
                     01FC 0238 025F 028D 0291 029B 029D 02A5 02B4 014A 01A9   0238, 028D, 0291, 029B,
                                                                              029D, 02A5, 02B4 match
                                                                              "Motorola" only; 025F:
                                                                              index ("DSKMOTOR, 244")
  'SEL[123]'         00A9 00FB 0110 0117 012E 018F 01A9 01AA 014A             all in the 2026-11-16
                                                                              extracts but two:
                                                                              00A9 matches ZDBPSEL1/2
                                                                              (ECS genlock bitplane
                                                                              select, not a drive);
                                                                              012E line 57 is CIA-B
                                                                              PRB's bit row "/MTR
                                                                              /SEL3 /SEL2 /SEL1 /SEL0"
                                                                              (agrees, nothing new)
  'DSKLEN'           0011 0030 0032 0060 018D 018E 0192 0193 01AC 023F 025F   0192, 0193 USED (2.4,
                                                                              2.5); 018D, 018E: the
                                                                              register list and the
                                                                              timing figures; the
                                                                              rest are register
                                                                              summaries and indexes
  'light' (other)    only non-drive senses (colour names, light pen, ring indicator); none bears

  RE-RUN (revision 2, 2026-11-24, Gate 2 N-1) with the protocol's own form (A-iv-bis):
  `LC_ALL=C /bin/grep -a -l -i -E <pattern> txt/*.txt` in /home/francesco/ahrm_adcd21/. The six
  patterns above give the SAME node lists. The P1 mechanisms the first sweep had no table for:
  pattern           hits (node)                                         disposition
  'PBON'            0146 0147 0148 0149                                 0146:23 "PBON 1 = Timer A output on PB6"
                                                                        and 0147:18-21 (CRA's bit table) USED
                                                                        (ADR-0091 Context 4); 0148, 0149 the
                                                                        same for CRB / PB7 (not P1's)
                    (node0135, which carries the PB6 override, says "CRx1", not "PBON"; it is in
                    sources_ground_truth.txt A6; node0136, toggle/pulse, USED, sha256 below)
  'identification'  000C 0042 0060 00A2 00AB 00AD 010F 0110 0111 018B   0110, 0111 USED (2026-11-16 A5); 010F the
                    0261 02C8                                           interface's index; the rest are not the
                                                                        disk ID (chip ID, Zorro, index pages)
  'daisy'           0110 0112 029B 02B1                                 0110, 0112 USED; 029B, 02B1 Zorro/A3000
  'DRESB'           00FB 0110 01A9 01AA                                 all four read (2026-11-16 A4; 01AA DRESB-)
  'INDEX'           00FB 0110 0114 0117 014A 018F 01A9 01AA (the signal) 01AA:45-48 USED; 00FB, 0110, 0114, 01A9 pin
                                                                        tables; 0117, 014A, 018F the CIA-B FLAG/
                                                                        index bit; also 0000 (contents), 001E
                                                                        (BLTxDAT, the word "index"), 0196 (disk
                                                                        interrupts, read: the index pulse to
                                                                        CIA-B FLAG, nothing per drive), 019A-019C
                                                                        (an HTML INDEX= attribute) and the
                                                                        alphabetic index pages 0240-028A
  'DKRD'            00FB 0110 0114 01A9 01AA 023D                       01AA:69-71 USED; 023D a glossary line
  These P1 mechanisms also rest on the sweeps ADR-0055 (R0449) and ADR-0061 (R0462, R0467)
  recorded for the same signals (releases/R0462_Drive_And_Medium/docs/sources/ahrm_disk_nodes.txt).
  New pins: node0146 txt sha256 66924b0b5b650da9d2a4fb7a98aaf5c52d898995895c937757fd780aa0da797a;
  node0147 03b698f77e405420661b699456f6abaaaae08f235d5399e0ce89bc003fe57bdc;
  node0136 99211b1c2370e513f5960cf2b347d969be5bb0a742e4ad5b08c02f7d7d528701.

  Figures (rule A-iv-quater): the outbound links of every node USED here (018F, 0114,
  0110, 01AA, 0192, 0193, 0111, 01AB, 0112, 018E, 018D) were extracted from their HTML;
  none links a Hard_Pics figure node. The ADCD rendering carries this chapter's timing
  figures as text inside node018E. Figure count bearing on this release: 0.

======================================================================
2. THE EXTRACTS
======================================================================
2.1 node018F (8 / Floppy Disk Controller / Table 8-5), txt sha256
    b40b20df5e7cfe0acc31469f1c04d386e69b1a546783eae1af70717b16b6b223, lines 48-59:
      "PB7   DSKMOTOR*    Disk motor control (active low).  This signal is
                         nonstandard on the Amiga system.  Each drive will latch
                         the motor signal at the time its select signal turns
                         on.  The disk drive motor will stay in this state until
                         the next time select turns on.  DSKMOTOR* also controls
                         the activity light on the front of the disk drive."
      "The drive will "remember" the state of its motor when it is not
                         selected.  All drive motors turn off after system
                         reset."
    Also in the repository: releases/R0462_Drive_And_Medium/docs/sources/ahrm_disk_nodes.txt:312-317.

2.2 node0114 (E / Internal Connectors / Internal Disk, J10), txt sha256
    4d6b6de73d29c0d3e93190199048622e2e914c264f3f4d68290da22015518437, lines 23 and 35:
      "4   MTR0D*(led)"
      "16  MTR0D*"
    (Also docs/research/osd_drives/sources_ground_truth.txt:100.)

2.3 The power LED, so it is not confused with the drive light:
    node0117 line 26: "PA1..LED*       led light (0=bright)/audio filter control (A500 & A2000)"
    node00EE line 46: "the brightness of the red "power" LED (CIA A $BFE001 - Bit 1: /LED)."

2.4 node0192 (DSKLEN), txt sha256 26196a8f9823c2b41af8be00d6a842f3fe3aec33fb5ae3cb4be88bec84c5b87b,
    lines 26-27, 39-45:
      "15      DMAEN   Secondary disk DMA enable"
      "14      WRITE   Disk write (RAM -> disk if 1)"
      "2. Set DSKLEN to $4000, thereby forcing the DMA for the disk to be
          turned off."
      "5. After the DMA is complete, set the DSKLEN register back to
          $4000, to prevent accidental writes to the disk."

2.5 node0193 (DSKBYTR), txt sha256 06b83ebd591845f2fd098425f2246e5318a04606416b4624cf59872be2f1f964,
    lines 35-40:
      "14      DMAON      Indicates when DMA is actually enabled.  All the
                         various DMA bits must be true.  This means the
                         DMAEN bit in  DSKLEN , and the DSKEN & DMAEN bits
                         in  DMACON ."
      "13      DISKWRITE  The disk write bit (in  DSKLEN ) is enabled."

2.6 node01AA (the disk interface signals), the lines that say WHICH drive acts:
      line 47: "A selected drive pulses this signal low once for each revolution of"  [INDEX-]
      line 71: "A selected drive will put out read data on this line."                [DKRD-]
      lines 76-78: "The system drives write data to all disks via this signal. The data
                    is only written when DKWEB- is active (low). Data is written only to
                    selected drives."                                                 [DKWDB-]
      lines 83-84: "This signal causes a selected drive to start writing data (provided
                    by DKWDB-) onto the disk."                                        [DKWEB-]

2.7 The keymap's F1-F4 (repository, not ground truth): src/hal/usbhid/am_keymap.c:50-51
      "// Function keys: the Amiga has F1-F10 only (0x50-0x59). F11/F12 unmapped."
      "{0x3A, 0x50}, {0x3B, 0x51}, {0x3C, 0x52}, {0x3D, 0x53}, ..."
    i.e. HID usages 0x3A-0x3D reach the Pi as Amiga raw codes 0x50-0x53.

======================================================================
3. NOT CONSULTED, AND WHY
======================================================================
  - WinUAE and vAmiga (hypothesis-grade, aminds_winuae_vamiga_reference_policy): not
    consulted. No claim of this record rests on an emulator; the drive light is settled
    as far as it can be by 2.1 and 2.2, and the write blink is declared an Aminds
    addition, not a hardware claim.
  - The Amiga 500 owner's manual / Commodore service manual: not in the Authorized
    Technical Ground Truth (Manifest §4.3.1) nor in the repository. What the A500 CASE's
    front-panel drive light is wired to is therefore UNSOURCED here (gate0_research.md
    section 3.3).
  - The RKRM Devices manual on trackdisk's write unit (a whole track per write): not
    re-fetched; only node00DF's "Each disk drive on the system has its own buffer which
    holds the track data going to and from the drive" (already in
    releases/R0462_Drive_And_Medium/docs/sources/rkrm_devices_disk_format_and_trackdisk.txt)
    is used, and the "one write lasts at least one revolution" reading built on it is
    marked [INF].
