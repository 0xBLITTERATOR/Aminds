EV_USB2_CH9_CH11 - USB 2.0 chapters 9 and 11, read at R0566's Gate 0
=====================================================================

Source: usb_20.pdf of usb_20_20250603.zip (sources_r0566.md item 1),
sha256 d39698a3...1d89f61. Page numbers: "p.N" is the printed page, "PDF n" the
file page (printed = PDF - 28 in both chapters). Quotations are verbatim from
the text layer (line breaks flattened); "..." marks an omission. Short extracts
only: the document is "All rights reserved".

Why it is read now: Roadmap v2.3 section 9B ("Owed before P1's Gate 2");
findings.md F1.7 dispositioned it "LOCATED, NOT READ", an on-topic "not read"
that protocol A-ii says must be resolved before Gate 2. P1 builds nothing from
it; its facts bind P3 (enumeration, the hub) and P4-P5 (the HID requests).

-------------------------------------------------------------------------------
A. SECTION DISPOSITIONS (protocol A-ii), every numbered section of both chapters
-------------------------------------------------------------------------------
Chapter 9, USB Device Framework (PDF 267-302):
  9.1 USB Device States, 9.1.1.1-9.1.1.6 ......... USED (the device state machine
      P3 drives: Attached, Powered, Default, Address, Configured; Suspended
      consulted, not used: no suspend in scope)
  9.1.2 Bus Enumeration .......................... USED (E-U1)
  9.2.1-9.2.5 Generic operations ................ USED for 9.2.2 (address) and 9.2.3
      (configuration); 9.2.5 power budgeting and remote wakeup consulted,
      irrelevant (no power management in scope, Roadmap v2.3 out of scope)
  9.2.6, 9.2.6.1-9.2.6.6 Request processing ...... USED (E-U2: the timings P3's
      state machine waits for)
  9.2.7 Request Error ............................ USED (STALL on an unsupported
      request, E-U3)
  9.3, 9.3.1-9.3.5 Device requests ............... USED (E-U3, the setup packet)
  9.4, 9.4.1-9.4.11 Standard requests ............ USED for 9.4.1, 9.4.3, 9.4.5,
      9.4.6, 9.4.7, 9.4.9 (CLEAR_FEATURE(ENDPOINT_HALT), GET_DESCRIPTOR,
      GET_STATUS, SET_ADDRESS, SET_CONFIGURATION, SET_FEATURE); 9.4.2, 9.4.4,
      9.4.8, 9.4.10, 9.4.11 consulted, not needed by an HID-only host except
      SET_INTERFACE for a multiple-TT hub (E-U7, erratum)
  9.5 Descriptors ................................ USED
  9.6.1 Device, 9.6.3 Configuration, 9.6.5 Interface, 9.6.6 Endpoint ... USED
      (bMaxPacketSize0, wTotalLength, the interface class triple, bInterval:
      E-U4)
  9.6.2 Device_Qualifier, 9.6.4 Other_Speed_Configuration ... consulted:
      relevant only to a high-speed device; the hub inside the VL805 is one
      (F1.5), so P3 reads them if the hub's descriptors are read at full speed
      (they are not: the VL805's USB 2 root port is high-speed, F1.5 [INF])
  9.6.7 String ................................... consulted, not needed (no
      string is shown to the user)
  9.7 Device Class Definitions ................... USED as the pointer to HID 1.11
      and to chapter 11 (the hub class)
Chapter 11, Hub Specification (PDF 325-466):
  11.1-11.11 (architecture, frame timers, EOF, internal port, downstream and
      upstream port state machines, repeater, bus state, suspend and resume,
      reset, power control) ........ consulted, IRRELEVANT to the host software
      except where named: they specify the hub's own hardware; 11.5.1.5
      (Resetting) and 11.11 (port power control, gangs) are USED through
      11.24's requests; 11.10 (hub reset behaviour) USED (a hub reset clears
      every change bit, 11.12.2)
  11.12.1-11.12.6 Hub controller ................. USED (E-U5: the Status Change
      endpoint, its bitmap, port change processing, enumeration handling)
  11.13 Hub configuration ........................ USED (E-U5: configuring enables
      the Status Change endpoint; port power after configuration)
  11.14.1, 11.14.1.1-11.14.1.3 TT overview ....... USED (E-U6: the HOST CONTROLLER
      performs the split transactions; single or multiple TT)
  11.14.2, 11.15-11.22 TT scheduling, split notation, the split state machines,
      bulk/control, periodic, interrupt, isochronous translation, TT error
      handling ....................... consulted, IRRELEVANT to the software:
      they are executed by the xHC and the hub (E-U8 is the cross-check);
      11.22's TT error handling is the residue P3 must see through the xHC's
      completion codes, not by implementing the state machines
  11.23.1 Standard descriptors for the hub class . USED (bDeviceClass 09h,
      bDeviceProtocol 1 single TT or 2 multiple TT; E-U7)
  11.23.2.1 Hub descriptor ....................... USED (E-U7: bNbrPorts,
      wHubCharacteristics with the TT Think Time, bPwrOn2PwrGood)
  11.24.1 Standard requests (Table 11-14) ........ USED (erratum: SET_INTERFACE
      for a multiple-TT hub)
  11.24.2, 11.24.2.1-11.24.2.13 Class requests ... USED for GetHubDescriptor,
      GetPortStatus with 11.24.2.7.1 and 11.24.2.7.2 (the status and change
      bits), SetPortFeature(PORT_POWER, PORT_RESET), ClearPortFeature(C_PORT_*),
      ClearTTBuffer (after a halted control or bulk endpoint behind the TT),
      ResetTT; GetTTState, StopTT, Get Bus State, SetHubDescriptor, the
      indicator and test features consulted, not needed

The two errata in the package (A-ii; both READ):
  errata-092800-1207001.pdf ("as of 12/7/2000"), 31 pages,
    sha256 1b94cd1cf303bdf0aba75a76d6a9333a357fa4ad626a57a76d6f132cb1498f23:
    chapter 9: Table 9-3's SET_FEATURE wIndex test selector ("No functional
    impact"); chapter 11: the status change endpoint's high-speed bInterval
    "should be 0CH (i.e. 2(12-1) or 256ms)" (p.410); a multiple-TT hub's
    second interface has bAlternateSetting 1 (p.410); Table 11-14,
    GET_INTERFACE and SET_INTERFACE "Standard for multiple TT hub operating
    at high-speed" (p.419); Table 11-21 bit 10 renamed "Full- or High-speed
    Device Attached" (p.427); the rest (11.2.1, 11.2.5.2, indicator texts)
    irrelevant. USED: E-U7.
  2002_05_28_errata.pdf ("as of May 28, 2002"), 7 pages,
    sha256 0d5d8aa0128ae08c78928765da3ab10d6ec913732e13f5357ed085a5ceabf481:
    chapter 9: bcdUSB 0200H for full and low speed devices too (9.6.1);
    chapter 11: power switching table, figures, the TT's DWORD buffering and
    a new 11.17.6 (bulk/control babble): hub-internal, irrelevant to the host
    software. Consulted.

-------------------------------------------------------------------------------
B. EXTRACTS (the facts P3-P5 will build on; none is used by P1's code)
-------------------------------------------------------------------------------
E-U1  9.1.2, p.243-244 (PDF 271-272), bus enumeration: "the host then waits for
      at least 100 ms to allow completion of an insertion process and for power
      at the device to become stable. The host then issues a port enable and
      reset command to that port." ... "The host assigns a unique address to the
      USB device, moving the device to the Address state." ... "The host reads
      the device descriptor to determine what actual maximum data payload size
      this USB device's default pipe can use." ... "the host assigns a
      configuration value to the device. The device is now in the Configured
      state".
E-U2  9.2.6, p.245-247 (PDF 273-275): "USB sets an upper limit of 5 seconds as
      the upper limit for any command to be processed." (9.2.6.1); "the USB
      System Software is expected to provide a 'recovery' interval of 10 ms
      before the device attached to the port is expected to respond to data
      transfers" (9.2.6.2); SetAddress: Status stage "within 50 ms", then "a
      SetAddress() recovery interval of 2 ms" (9.2.6.3); a standard request
      with a data stage to the host: "the first data packet to the host within
      500 ms" (9.2.6.4); "a reset on a hub port takes at least 10 ms to
      complete. The SetPortFeature(PORT_RESET) ... request 'completes' when the
      reset on the port is initiated. Completion of the reset operation is
      signaled when the port's status change is set" (9.2.6).
E-U3  9.3, Table 9-2, p.248 (PDF 276): "Every Setup packet has eight bytes":
      bmRequestType (D7 direction, D6..5 type 0 standard 1 class 2 vendor, D4..0
      recipient 0 device 1 interface 2 endpoint 3 other), bRequest, wValue,
      wIndex, wLength. Table 9-4 (p.251): GET_STATUS 0, CLEAR_FEATURE 1,
      SET_FEATURE 3, SET_ADDRESS 5, GET_DESCRIPTOR 6, SET_DESCRIPTOR 7,
      GET_CONFIGURATION 8, SET_CONFIGURATION 9, GET_INTERFACE 10, SET_INTERFACE
      11, SYNCH_FRAME 12. Table 9-5: DEVICE 1, CONFIGURATION 2, STRING 3,
      INTERFACE 4, ENDPOINT 5, DEVICE_QUALIFIER 6, OTHER_SPEED_CONFIGURATION 7.
      Table 9-6 (p.252): ENDPOINT_HALT 0. "If an unsupported or invalid request
      is made to a USB device, the device responds by returning STALL".
E-U4  9.6.1 and 9.6.6: bMaxPacketSize0 "(only 8, 16, 32, or 64 are valid)"; "If
      the device is operating at high-speed, the bMaxPacketSize0 field must be
      64". bInterval: "For full-/low-speed interrupt endpoints, the value of
      this field may be from 1 to 255. For high-speed interrupt endpoints, the
      bInterval value is used as the exponent for a 2^(bInterval-1) value"
      (PDF 299). Cross-check owed at P4 (B-i): the xHC's Endpoint Context
      Interval field is in a different unit (xHCI 1.2c section 6.2.3.6); the
      conversion is P4's to state from both texts.
E-U5  11.12.1-11.12.4 and 11.13 (p.336-341, PDF 364-369): "the Status Change
      endpoint. The host system receives port and hub status change
      notifications through the Status Change endpoint. The Status Change
      endpoint is an interrupt endpoint. If no hub or port status change bits
      are set, then the hub returns an NAK"; change bits "remain set until
      cleared directly by the USB System Software through a ClearPortFeature()
      request or by a hub reset"; the bitmap: "The hub reports any changes in
      hub status in bit zero", port n in bit n, rounded up to bytes. 11.12.6:
      on attach "The host will accept the status change report and request a
      SetPortFeature(PORT_RESET) on the port"; speed from Get_Status(PORT):
      PORT_LOW_SPEED low; neither bit full; PORT_HIGH_SPEED high. 11.13:
      "Configuring a hub enables the Status Change endpoint. The USB System
      Software may then issue commands to the hub to switch port power on and
      off".
E-U6  11.14.1.2 (p.343, PDF 371): "The host controller uses the split
      transaction protocol for initiating full-/low-speed transactions via the
      TT ... A high-speed split transaction has two parts: a start-split and a
      complete-split. Split transactions are only used between the host
      controller and a hub." 11.14.1.3 (p.344): "A hub can have one TT for all
      downstream facing ports ... or ... one TT for each downstream facing port.
      The hub must report its organization in the hub class descriptor."
E-U7  11.23.1 (p.407-408, PDF 435-436): "A hub that has a single TT must set the
      bDeviceProtocol field of the device descriptor to one(1) ... A multiple TT
      hub must set the bDeviceProtocol field of the device descriptor to two
      (2)"; HUB_CLASSCODE 09H. 11.23.2.1, Table 11-13 (p.417-418, PDF 445-446):
      bDescriptorType "29H for hub descriptor"; bNbrPorts; wHubCharacteristics
      D1..D0 power switching (00 ganged, 01 individual), D2 compound device,
      D4..D3 over-current mode, D6..D5 "TT Think TIme" (00 at most 8 FS bit
      times ... 11 at most 32), D7 port indicators; bPwrOn2PwrGood "Time (in
      2 ms intervals) from the time the power-on sequence begins on a port
      until power is good on that port". Tables 11-15/16/17 (p.420-422):
      GetPortStatus 10100011B GET_STATUS wIndex Port, wLength Four;
      SetPortFeature / ClearPortFeature 00100011B; ClearTTBuffer 00100011B
      bRequest CLEAR_TT_BUFFER 8; RESET_TT 9; feature selectors PORT_RESET 4,
      PORT_POWER 8, C_PORT_CONNECTION 16, C_PORT_ENABLE 17, C_PORT_SUSPEND 18,
      C_PORT_OVER_CURRENT 19, C_PORT_RESET 20. Table 11-21 (p.427, PDF 455):
      wPortStatus bit 0 PORT_CONNECTION, 1 PORT_ENABLE, 2 PORT_SUSPEND, 3
      PORT_OVER-CURRENT, 4 PORT_RESET, 8 PORT_POWER, 9 PORT_LOW_SPEED, 10
      PORT_HIGH_SPEED (erratum 12/7/2000: renamed "Full- or High-speed Device
      Attached"), 11 PORT_TEST, 12 PORT_INDICATOR. Errata (12/7/2000): the
      high-speed status change endpoint's bInterval "should be 0CH"; a
      multiple-TT hub's SET_INTERFACE is "Standard" (Table 11-14).
E-U8  CROSS-CHECK against xHCI 1.2c (admitted primary; B-i, a second primary
      passage): the xHC builds the split tokens itself from fields software
      sets. xHCI 1.2c p.81 (section 4.3.7, Low-Speed/Full-Speed Device Support): "To generate the Split Transaction token, the
      xHC requires parameters associated with the target hub ... This
      information shall be provided by system software in the Multi-TT (MTT),
      Parent Hub Slot ID and Parent Port Number fields of the device's Slot
      Context." ... "Refer to section 8.4.2 of the USB2 spec. for more
      information on Split Transaction tokens, and section 11.14 for
      Transaction Translator information." p.85 (section 4.5.2, Slot Context Initialization; Configure Endpoint for a
      hub): "Hub = '1'. Number of Ports = bNbrPorts from the USB Hub
      Descriptor. If the device Speed = High-Speed ('3'): TT Think Time (TTT) =
      Value of the TT Think Time sub-field (USB2 spec, Table 11-13) ...
      Multi-TT (MTT) = '1' if the Multi-TT Interface of the hub has been
      enabled with a Set Interface request, otherwise '0'."
E-U9  Reached from 9.1.2 (A-i: link followed): 7.1.7.5, reset: "The reset
      signaling must be driven for a minimum of 10ms (TDRST)"; "resets from
      root ports have a duration of at least 50 ms (TDRSTR)"; "the reset
      recovery time 10 ms (TRSTRCY)" (PDF lines of the text layer at 7.1.7.5;
      chapter 7 is not otherwise read).

-------------------------------------------------------------------------------
C. WHAT THIS CHANGES IN THE MILESTONE'S PICTURE (for P3's Gate 0; nothing for P1)
-------------------------------------------------------------------------------
C1 The Roadmap's "the hub driver and split transactions ... are mandatory"
   (section 9B Scope, after F1.5) is RIGHT about the hub driver and needs a
   precise reading for the split transactions: E-U6 and E-U8 agree (two
   primary documents, B-i) that the split transactions are generated by the
   host controller; Aminds' software implements the hub CLASS driver (11.12,
   11.13, 11.23, 11.24) and fills the Slot Context's hub and TT fields
   (Hub, Number of Ports, TTT, MTT; Parent Hub Slot ID and Parent Port Number
   for each device behind the hub), and handles the TT's error residue
   (ClearTTBuffer, ResetTT) through the xHC's completion codes. It does NOT
   implement 11.15-11.22's state machines. This is a reading of the
   specifications, not yet of the VL805; U5 (the VLI_HUB_TT_QUIRK, F1.6)
   stays P3's and the board's.
C2 The timings P3's state machine waits for are now sourced (E-U1, E-U2, E-U9:
   100 ms after attach, 10 ms port reset, 10 ms recovery, 50 ms + 2 ms around
   SET_ADDRESS, 5 s upper bound, bPwrOn2PwrGood x 2 ms after port power).
   The findings record's "The session's recollection of its interval and
   timing figures is not cited" (F1.7) is discharged by these citations.
C3 The research's [INF] that the devices are reached through a hub with a TT
   (F1.5) is consistent with chapter 11: a low- or full-speed device behind a
   high-speed hub is reached by split transactions only (E-U6). Whether the
   VL805's internal hub is single or multiple TT is read from its descriptor
   at P3 (E-U7), not assumed.
