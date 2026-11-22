R0566 GATE 0 - THE FOUR SOURCES OWED BEFORE P1's GATE 2, LOCATED AND PINNED
==========================================================================

Owed by Roadmap v2.3 section 9B *Native USB Input* ("Owed before P1's Gate 2":
"USB 2.0 chapters 9 and 11 read; the HID Usage Tables' keyboard page
re-checked; a public source for the PCI configuration header sought; the scope
of Intel's xHCI adopter terms read"), by docs/research/usb_native/findings.md
F7 A-ii and F1.7, and by register row R-USB-SRC
(NATIVE_USB_INPUT_MILESTONE_STATE.md).

Retrieval date: 2026-11-22 (times UTC are in the evidence files).
Local copies: OUTSIDE the repository, in
/home/francesco/aminds-build/ref-notes-usb/r0566-sources/ (each download in its
own directory: usb2/, intel/, pci/), and the research's earlier copies in
/home/francesco/aminds-build/ref-notes-usb/web/specs/. Nothing below is
committed except this list and the short extracts in the ev_*.txt files of this
folder: the documents are their publishers' and "All rights reserved" (the
project's practice: R0460, ADR-0073 S4). Text layers were extracted with
pypdf 5.4.0 (tools/pdftxt.py, tools/pdftxt_dec.py of this folder, run with
python3 -I).

------------------------------------------------------------------------------
1. USB 2.0, chapters 9 and 11  (S-USB2 of the research; owed: "read")
------------------------------------------------------------------------------
Package:  usb_20_20250603.zip, 14,489,344 bytes
          sha256 5fe9c53c04033818af396e8852b3acbca5c3a76ba92fab549fd81cd0ea7b3692
URL:      https://www.usb.org/sites/default/files/usb_20_20250603.zip
          (public, no registration; fetched with curl, HTTP 200, 2026-11-22T12:18Z)
Document: usb_20_20250603/usb_20_20240927/usb_20_20240927/usb_20.pdf
          "Universal Serial Bus Specification, Revision 2.0, April 27, 2000"
          sha256 d39698a33486c399124af92bd02e4f978fd9a836b5cf4e52e6e4633eb1d89f61
          650 pages; 0 pages with less than 20 characters of text (A-iv)
Terms:    "Copyright (C) 2000, Compaq ... All rights reserved." and the
          "INTELLECTUAL PROPERTY DISCLAIMER": "THE PROVISION OF THIS
          SPECIFICATION TO YOU DOES NOT PROVIDE YOU WITH ANY LICENSE ... TO
          ANY INTELLECTUAL PROPERTY RIGHTS" (PDF p.2, printed p.ii).
          Section 1.4: adopters who sign the USB 2.0 Adopters Agreement get
          "access to a reciprocal royalty-free license ... to certain
          intellectual property contained in products that are compliant".
          The package carries that agreement:
          "USB 2_0 Adopters Agreement - PDF Submission Update 20230216.pdf",
          sha256 ee6f829e5b3f8fd8fc7b3c0250a4573cd5f525f869b215590409de0ee5c94e47,
          6 pages: a patent licence among signatories (its 1.5 "Compliant
          Portion", 1.7 "Necessary Claims"), the same shape as Intel's xHCI
          agreement (section 4 below). Read; nothing in it binds a party
          that has not signed.
Ranges:   chapter 9 "USB Device Framework" PDF pp.267-302 (printed 239-274);
          chapter 11 "Hub Specification" PDF pp.325-466 (printed 297-438).
Read:     ev_usb2_ch9_ch11.md (section dispositions, A-ii; extracts).
Status:   READ (owed item 1 discharged).

------------------------------------------------------------------------------
2. HID Usage Tables 1.7, the keyboard page  (S-HUT; owed: "re-checked")
------------------------------------------------------------------------------
Document: HID Usage Tables, Version 1.7 (2026-01-27), 441 pages
          sha256 65e85bd8cb146a7ee5c905bf5ab0a12a6d6925d1c866bad609a772fbdfeb8df5
URL:      https://usb.org/sites/default/files/hut1_7.pdf (the research's copy,
          retrieved 2026-11-21; its sha256 re-verified 2026-11-22)
Section:  10 "Keyboard/Keypad Page (0x07)", PDF pp.90-95 (printed 89-94),
          the usage table 0x00-0xE7 and its footnotes.
Read:     ev_hut_keyboard_recheck.md (all 90 usages am_keymap.c maps, each
          with its HUT 1.7 name; the four usages the firmware treats specially).
Status:   RE-CHECKED, no discrepancy (owed item 2 discharged).

------------------------------------------------------------------------------
3. A public source for the PCI configuration header  (S-PCISIG; owed: "sought")
------------------------------------------------------------------------------
3a. xHCI 1.2c itself (ALREADY ADMITTED PRIMARY by his Q3 3a):
    Intel 868295, Revision 1.2c, October 2025,
    sha256 0b06318005c3e0c8b896f2a002c2a3c78426b5fdacac4ad1cc02ffec15835190
    (the research's copy), section 5.2 "PCI Configuration Registers (USB)",
    PDF pp.339-342: "PCI-based xHCs are required to implement a PCI, Type 0
    PCI device header as depicted below", Figure 5-1 (the Type 00h header:
    Vendor ID 00h, Device ID 02h, Command 04h, Status 06h, Revision ID 08h,
    Class Code 09h, Cache Line Size 0Ch, Master Latency Timer 0Dh, Header
    Type 0Eh, BIST 0Fh, BAR0 10h, BAR1 14h, Subsystem Vendor ID 2Ch,
    Subsystem ID 2Eh, Capabilities Pointer 34h, Interrupt Line 3Ch,
    Interrupt Pin 3Dh, SBRN 60h, FLADJ 61h), Class Code 0C0330h (5.2.2).
    It covers the VL805's own header (a Type 0 xHC). It does not give the
    Command register's bit meanings, the BAR encoding, or the Type 1
    (bridge) header that the BCM2711's root port presents; it refers to
    "the PCI Specification or the PCIe Specification ... published by the
    PCI Special Interest Group (SIG)", which stays unobtained (members).
3b. Intel, "10th Generation Intel Core Processor Datasheet, Volume 2 of 2",
    Document Number 615212-003, May 2020, 395 pages.
    URL:    https://cdrdv2-public.intel.com/615212/615212-003.pdf
            (public, no registration; curl HTTP 200, 2026-11-22T12:23Z)
    sha256  0b4936ca7eeed4fbcdfd741cdf4c0a138b70d07041cba73c8c1aab8af633c345
    Terms:  "No license (express or implied, by estoppel or otherwise) to any
            intellectual property rights is granted by this document"; and
            "You may not use or facilitate the use of this document in
            connection with any infringement or other legal analysis
            concerning Intel products described herein" (PDF p.2). Aminds'
            use (the layout of standard header fields, for a non-Intel
            device) is neither.
    Used:   chapter 14, the PCI Express controller's Type 1 header (Table
            14-1, PDF pp.336-337: PBUSN 18h, SBUSN 19h, SUBUSN 1Ah, MBASE
            20h, MLIMIT 22h, PMBASE 24h, PMLIMIT 26h, CAPPTR 34h, BCTRL 3Eh,
            Header Type 81h); the Command register's bits (BME bit 2, MAE bit
            1, IOAE bit 0; PDF p.340); a 64-bit memory BAR's encoding
            (MEMTYP bits 2:1 = 10b "64 bit base address", PREFMEM bit 3, MIOS
            bit 0; PDF p.96).
    Grade:  NOT YET ADMITTED. Proposed: vendor-secondary for the layout and
            bit positions of the standard PCI header fields only, as an
            independent second witness beside the Linux/U-Boot/Circle
            lineage (which counts as one, F2.4); the header stays a
            hypothesis confirmed on the board (his Q3 3d, unchanged). His
            decision: question D2 of domande.md.
Read:     ev_pci_header.md.
Status:   SOUGHT AND FOUND, PARTIAL: a primary source (3a) for the Type 0
          header layout, and a public vendor document (3b) for the Type 1
          layout and the Command and BAR bits; no public PCI-SIG text
          (owed item 3 discharged as "sought").

------------------------------------------------------------------------------
4. Intel's xHCI adopter terms  (F2.2 [UNKNOWN]; owed: "read"; his N6 a)
------------------------------------------------------------------------------
Pointer:  Intel's "Universal Serial Bus Specifications" page
          (https://www.intel.com/content/www/us/en/products/docs/io/universal-
          serial-bus/universal-serial-bus-specifications.html) lists "xHCI
          Rev1.2c" (getContent/868295), "xHCI Rev2.0" (getContent/868296) and
          "Adopters Agreement for xHCI Specification for USB", linked to
          /content/www/us/en/io/universal-serial-bus/xhci-adopters-agreement.html,
          which on 2026-11-22 answers 301 to Intel's 404 redirector: the link
          is dead.
Document: "EXTENSIBLE HOST CONTROLLER INTERFACE (xHCI) SPECIFICATION FOR
          UNIVERSAL SERIAL BUS - ADOPTERS AGREEMENT", footer "USB XHCI Adopter
          Agmt (12.08.08)", 7 pages (PDF metadata: created 2012-03-10, modified
          2019-01-15, title "Extensible Host Controller Interface(xHCI)
          Specification for USB"); owner-password encrypted (RC4-128, empty
          user password), read normally.
URL:      https://www.intel.es/content/dam/www/public/us/en/documents/
          technical-specifications/xhci-adopters-agreement.pdf
          (found by a web search; intel.com and intel.es refused curl with
          HTTP 403; fetched through the session's WebFetch tool, 2026-11-22)
sha256    dcde8199055aeedba0866734b0870ffe6c216ffc595fbbf1f228364e0c3d39ec
Read:     cover to cover; ev_intel_xhci_adopters.md.
Finding:  it does NOT bind Aminds (no obligation on a party that has not
          signed it; reading and implementing the specification are not
          conditioned on it). By his N6 a it therefore does not go back to
          him. Recorded, with its one residual (no patent licence is received
          without signing), in ev_intel_xhci_adopters.md.
Status:   READ (owed item 4 discharged).

------------------------------------------------------------------------------
5. Sources consulted on the way and their dispositions (A-ii)
------------------------------------------------------------------------------
- USB 2.0 section 7.1.7.5 (reset timings TDRST, TDRSTR, TRSTRCY): reached
  from 9.1.2's "Refer to Section 7.1.7.5"; consulted (ev_usb2 E-U9); chapter 7
  is otherwise not owed and not read.
- xHCI 1.2c sections 4.3.7 (p.81) and 4.5.2 (p.85) (the Slot Context's hub and TT fields):
  read as the cross-check of chapter 11 (B-i), ev_usb2 E-U8.
- The other 34 files of the USB 2.0 package (ECNs, errata, OTG, Micro-USB,
  HSIC, LPM): listed (unzip -Z1), not read. FOUR OF THEM ARE ON CHAPTER 9
  OR 11'S SUBJECTS and are owed before P3's Gate 2 (ADR-0088 S1's USB 2.0
  row): "USB2_LinkPowerMangement_ECN[final].pdf" (sha256 9774dc93323695b44c77
  81d2bc18bdd4dddefb936c185eea9fa792d92a3bd75d), "USB2-LPM-Errata-final.pdf"
  (824c06e7cc05cc189a8e0039d3c8dc39f82caf32f603c63363cb24a6efe205f7),
  "InterfaceAssociationDescriptor_ecn.pdf" (494239252b46aed214ef4a22828c0a62
  3b0ec0dac812ef249dc49a1d995c08a7), "ECN for Core Spec TEST_MODE selector
  values.pdf" (12fe237ad69f8d217892f4b48a7f64d022f2f73e71fce8996e8638b5058cc
  68b); hashes taken from the package's members, 2026-11-22. P1 builds
  nothing from chapter 9 or 11. (2026-11-22, R0566 after Gate 2 attempt 1,
  C-5: this said "none is on chapter 9 or 11's subject except possibly" the
  two errata, which was false for these four. Fixed, not worked around.)
  The two errata "2002_05_28_errata.pdf" and
  "errata-092800-1207001.pdf" ARE READ (ev_usb2_ch9_ch11.md, "The two
  errata in the package (A-ii; both READ)", with their sha256): neither
  touches a fact P1 decides on (P1 builds nothing from them; they bind P3).
  (2026-11-22, R0566 Gate 1: this said the two errata were "NOT READ and are a
  Gate 2 item", contradicting ev_usb2_ch9_ch11.md and gate0_research.md
  section 2, which record them read. Fixed, not worked around.)
- The U-Boot 2020 mailing-list thread (S-UBML): not re-tried; it is a pointer
  to a commit, not an owed source.
