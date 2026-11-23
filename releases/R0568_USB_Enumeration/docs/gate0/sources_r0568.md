R0568 GATE 0 - SOURCES READ, THEIR PINS, AND THE DISPOSITIONS OWED BEFORE P3's GATE 2
=====================================================================================

Local copies stay OUTSIDE the repository (ADR-0088 S7), under /home/francesco/aminds-build/ref-notes-usb/. Only short
attributed extracts are committed (docs/gate0/ev_extracts.txt). Every hash below was computed by the session on
2026-11-23 unless it says "as pinned by".

1. SOURCES ALREADY ADMITTED (ADR-0088), AT THEIR PINS
  - xHCI 1.2c, Intel 868295 [PRIMARY, S1]: sha256 0b06318005c3e0c8b896f2a002c2a3c78426b5fdacac4ad1cc02ffec15835190 (as
    pinned by ADR-0088 S1); text layer ref-notes-usb/spectxt/868295.txt.
  - USB 2.0, usb.org package usb_20_20250603.zip [PRIMARY, S1]: package sha256 5fe9c53c04033818af396e8852b3acbca5c3a
    76ba92fab549fd81cd0ea7b3692 (recomputed, equal to ADR-0088's); usb_20.pdf d39698a3... (ADR-0088); text layers
    ref-notes-usb/r0566-sources/usb_20.txt and the two errata .txt beside it.
  - HID 1.11 [PRIMARY, S1]: sha256 206272da... (ADR-0088); text ref-notes-usb/spectxt/hid1_11.pdf.txt.
  - raspberrypi/documentation at 97485d9742bcd15765f208d8c01735d74d542650 [VENDOR, S3]: usb-bus-on-raspberry-pi.adoc,
    sha256 b5ee38f0c0ea1c80896ff4bff0518d007694812f966cf0506c2ac9606d082721 (equal to research sources.md S-RPDOC).
  - rpi-6.12.y at dcc3a57b [HYP, S2, the VL805 quirks only]: read through R0566's notes (ref-notes-usb/
    linux_uboot_web_findings.txt §3.2); the exact VLI_HUB_TT_QUIRK condition is re-read at the pin at Gate 1.
  - DDI 0487 M.d [PRIMARY, Manifest §4.3.1]: DDI0487M_d_a-profile_architecture_reference_manual.pdf, sha256 80d589a4645f
    eba6bdb9d77edfaf04d4394d5d5444a4c41f97cf4fdd20eee3d5 (as pinned by R0546's extract, releases/R0546_Flip_Core/docs/
    sources/ddi0487_md_d12_physical_counter.txt); local /home/francesco/aminds-sources/ddi0487/; D12.2.3 extracted here
    with pypdf over page indexes 7930-7949 (X8).

2. THE FOUR USB 2.0 PACKAGE FILES OWED BEFORE P3's GATE 2 (ADR-0088 S1, revision 2, Gate 2 C-5; its Register row)
  Extracted from the pinned package (unzip -j) into ref-notes-usb/r0568-sources/ecn/; each PDF's sha256 equals the one
  ADR-0088 S1 lists. Text layers beside them. READ COVER TO COVER (a subagent read each whole; the session checked the
  dispositions against the texts at the cited pages).

2.1 USB2_LinkPowerMangement_ECN[final].pdf, sha256 9774dc93323695b44c7781d2bc18bdd4dddefb936c185eea9fa792d92a3bd75d,
    "USB 2.0 Link Power Management Addendum", 29 pages (dated "7/2007" by its errata).
  What it changes: overrides Table 8-1 (the EXT PID and the LPM token, p.5-8) and Table 11-17 (p.23); adds the USB 2.0
  Extension device capability (bmAttributes bit 1 "LPM"), "only available with a BOS descriptor set", and "Devices that
  support the BOS descriptor must have a bcdUSB value of 0201H or larger" (p.9); adds PORT_L1 = 10, C_PORT_L1 = 23
  (p.24), wPortStatus bit 5 PORT_L1 (p.25), wPortChange bit 5 C_PORT_L1 (p.27), the SET_AND_TEST request (p.28), and the
  L1 port states (p.21-22). "a device that supports LPM will continue to work properly with older hosts. The only time
  LPM is used is when a device properly acknowledges a sleep transaction" (p.2).
  DISPOSITION: read whole; changes for P3: none. P3 treats bcdUSB 0201h/0210h as 0200h, never requests the BOS
  descriptor, masks wPortStatus/wPortChange bit 5 (PORT_L1 "gets set as a side-effect of a successful
  SetandTestPortFeature(PORT_L1)", p.25, which P3 never sends), and never issues SET_AND_TEST or selectors 10 and 23.
  On the controller side LPM stays dormant: PORTPMSC's fields default 0 and HLE is RsvdZ without HLC (xHCI 1.2c Table
  5-30, p.383-384); software LPM starts only by writing PLS (§4.23.5.1.1, p.318), which P3 never does.

2.2 USB2-LPM-Errata-final.pdf, sha256 824c06e7cc05cc189a8e0039d3c8dc39f82caf32f603c63363cb24a6efe205f7, "USB 2.0 ECN
    Errata for Link Power Management 9/28/2011", 8 pages.
  What it changes: HIRD renamed BESL and new USB 2.0 Extension bits (p.1-5); SET_AND_TEST codes; the LPM token's ENDP
  zero (p.8); and directly in core USB 2.0, Table 11-16 re-issued with GET_TT_STATE 10, STOP_TT 11, SET_AND_TEST 12 and
  value 2 "RESERVED (used in previous specifications for GET_STATE)" (p.6-7). Text-layer caveat: struck and inserted
  text are merged; every merged figure is L1-only.
  DISPOSITION: read whole; changes for P3: none. The hub request codes P3 uses (0, 1, 3, 6, 8, 9) are unchanged by the
  re-issued Table 11-16; P3 sends neither 2, 10, 11 nor 12.

2.3 InterfaceAssociationDescriptor_ecn.pdf, sha256 494239252b46aed214ef4a22828c0a623b0ec0dac812ef249dc49a1d995c08a7,
    "Interface Association Descriptors", 5 pages.
  What it changes: descriptor type INTERFACE_ASSOCIATION = 11 (with OTG 9, DEBUG 10) added to the descriptor-type
  table (the ECN says "table 9-6"; the base text's descriptor-type table is Table 9-5, a slip in the ECN); the IAD's
  eight fields (p.4); "must be located before the set of interface descriptors ... for the interfaces it associates"
  (p.4); "cannot be directly accessed with a GetDescriptor() or SetDescriptor() request" (p.4). "The new descriptors
  are ignored by system software. The interfaces they describe don't change" (p.2); "For older operating systems
  versions, the new descriptors will be ignored and the old mechanisms will prevail" (p.3). The class codes for
  multi-interface functions are not given in this file (p.2: "will be allocated ... documented on the usb.org
  website").
  DISPOSITION: read whole; changes for P3: ONE PARSER RULE, already the base text's (§9.5): the configuration is walked
  by bLength and types 9, 10, 11 and every unknown type are skipped; a device whose bDeviceClass is not 0 or 9 is still
  bound per interface descriptor; no IAD is required and none is requested.

2.4 ECN for Core Spec TEST_MODE selector values.pdf, sha256 12fe237ad69f8d217892f4b48a7f64d022f2f73e71fce8996e8638b505
    8cc68b, "USB TEST_MODE selector values", 3 pages.
  What it changes: Table 9-7 only, selectors 06h-07h "On-The-Go and Embedded Host Test Functions" (p.1, p.3); "No
  impact, as these values are currently reserved" (p.1). Retained text: "A device must be able to accept a
  SetFeature(TEST_MODE, TEST_SELECTOR) request when in the Default State" and "must have its power cycled to exit test
  mode" (p.3).
  DISPOSITION: read whole; changes for P3: none. P3 never sends SetFeature(TEST_MODE) (feature selector 2, Table 9-6)
  or SetPortFeature(PORT_TEST = 21), and never writes PORTPMSC's Port Test Control (xHCI Table 5-30, p.384). A host
  test asserts that no request with wValue 2 and SET_FEATURE to a device recipient is built (the hazard: a device left
  in test mode until power-cycled).

  REGISTER: ADR-0088's row "the four USB 2.0 package files on chapter 9/11 subjects ... owed ... P3's Gate 2" is
  DISCHARGED by this section, subject to the Gate 2 reviewer's acceptance (ADR-0090's Amends table annotates ADR-0088
  S1 and its Register at ratification).

3. A SOURCE FETCHED AND PINNED, NOT ADMITTED (question D1)
  USB 3.2 Specification, Revision 1.1, June 2022, USB 3.0 Promoter Group, published by usb.org.
    Page: https://www.usb.org/document-library/usb-32-revision-11-june-2022 (fetched 2026-11-23, HTTP 200).
    File: https://www.usb.org/sites/default/files/usb_32_202206_1.zip, fetched 2026-11-23 by curl, 25,150,630 bytes,
      sha256 a0bd7833e466f8be4e7b2466efa8d051fc6934e4651d588efb72d98144755ddd (the zip's entries are dated 2026-11-02:
      a republication of the June 2022 text).
    Document used: "USB 3.2 Revision 1.1.pdf", sha256 26e025a56ce0352f4f91fcaaca67b622d8e9e030ca429804bf7da98f52e674fd,
      569 pages, 0 near-empty; text layer ref-notes-usb/r0568-sources/usb32/usb32_r11.txt.
    Terms (p.2): "THE PROVISION OF THIS SPECIFICATION TO YOU DOES NOT PROVIDE YOU WITH ANY LICENSE, EXPRESS OR IMPLIED,
      BY ESTOPPEL OR OTHERWISE, TO ANY INTELLECTUAL PROPERTY RIGHTS"; "Copyright (C) 2022 USB 3.0 Promoter Group. All
      rights reserved." The package carries a USB 3.0 adopters agreement of the USB 2.0 package's shape (ADR-0088 S6),
      not read: nothing here depends on it.
    Why it is needed: xHCI 1.2c defines the Slot Context's Route String only by reference to "section 8.9 the USB3
      specification" (X1), and requires it accurate for USB 2 devices too (X4). No admitted source gives the format.
    Proposed admission (D1 a): PRIMARY for section 8.9 (8.9-8.9.3) only, the Route String's format, for the xHCI Slot
      Context field and nothing else; every other section "needs asking" (ADR-0088 S5). Extract: X5.

4. NOT READ, RECORDED (protocol A-ii)
  - xHCI 1.0 itself (not located, ADR-0088 S1); the PCI-SIG texts (not obtained, ADR-0088 S4).
  - USB 3.2 beyond 8.9: no SuperSpeed in scope (Roadmap §9B, Out of scope).
  - The implementations for anything but the VL805 quirks (ADR-0088 S2): not read for the hub, the enumeration or the
    xHCI programming model; a divergence seen in R0566's notes (the hub fields set by another command) is recorded in
    the record (E2.9) and not followed.
