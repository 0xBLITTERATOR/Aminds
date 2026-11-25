R0568 - NATIVE USB INPUT, P3: ENUMERATION ON CORE 3 - GATE 0 RESEARCH RECORD
============================================================================

Date: 2026-11-23. Branch r0568-gate0, from origin/main 09a66ad7 (R0566 FROZEN and merged).
Model in force: Opus 5.5 (claude-opus-5-5). .claude/settings.json carries no model key. The Gate Model Policy puts
  Gate 0 on Sonnet (CONCURRENT_RELEASE_PROTOCOL.md rules 10-13). This Gate 0 ran on Opus, the model of the session in
  force: a recorded deviation (rule 14; CLAUDE.md, "Model changes are never a reason to stop"), as at R0566 and R0567.
  Three read-only research subagents ran on the same model: one over xHCI 1.2c, one over USB 2.0 chapters 7, 9 and 11
  with both errata, and one over the four USB 2.0 package files owed before this Gate 2. The session spot-checked
  their load-bearing citations against the text layers (section 0.3).
Standing: Gate 0 of a release (Manifest v2.2 §11; Roadmap v2.3 §9B, P3's row). No src/ change. Nothing was built and
  nothing was run (R0567's Gate 3 holds the host). Nothing was run on the board.
Non-normative where it disagrees with the Manifest, the Roadmap, a ratified ADR or the active state file (§11.1).

Files of this record (all under releases/R0568_USB_Enumeration/):
  docs/gate0_research.md      this record (cited "R0568 G0 n.m")
  docs/gate0/ev_extracts.txt   short verbatim extracts with pages (cited "X<n>")
  docs/gate0/sources_r0568.md the sources read here, their pins, and the dispositions of the four USB 2.0 files
  docs/gate0/sitting_plan.md  the minimal plan for S2 (Italian, his table form)
  docs/gate0/domande.md       the questions for Francesco (Italian)
  R0568_USB_Enumeration.md    the Release Document draft

Grades. [PRIMARY] a source ADR-0088 S1 makes primary, read at the cited page: an ESTABLISHED fact for the controller's
  or the bus's programming model. [PRIMARY-CAND] a primary-grade text not yet admitted (section 0.2). [VENDOR] ADR-0088
  S3. [HYP] ADR-0088 S2 (Linux, U-Boot, Circle; only for the PCIe registers, the tag and the VL805 quirks; one witness
  on PCIe; confirmed on the board before anything is built on it) or a P2 hypothesis H1-H17 (ADR-0089) not yet read at
  S1. [REPO] this repository at 09a66ad7. [OBS] a board observation already on record. [INF] this record's inference.
  [CONV] a convention this record proposes (Manifest §7.2: a chosen value with its reason). Every fact below is either
  ESTABLISHED ([PRIMARY], [REPO], [OBS]) or a HYPOTHESIS ([HYP], [PRIMARY-CAND], [VENDOR] board facts, [INF]).


0. WHAT P3 IS, THE PREMISES, AND THE SOURCES
-------------------------------------------

0.1 The row. Roadmap v2.3 §9B, P3: "The worker on core 3; port power, reset and status change; Address Device;
  descriptors; the internal hub enumerated first, alone, then the devices behind it through the TT; configuration;
  plug and unplug; the device tree printed" - proved on the host "the enumeration state machine against a scripted
  controller model; the board: U5, U6, U7"; risk "high: hub and TT, VL805 quirks". Sitting S2: "the enumeration
  image, one boot ... the hub, the TT, every device's descriptors and address, plug and unplug, the Competition Pro's
  behaviour on the VL805 (U5-U7) ... keyboard, mouse and joystick on the Pi's sockets". The keyboard, mouse and
  joystick HID decode are P4 and P5 (N2 a: the virtual wire is born in P4).

  His decisions, premises not reopened: "decisione b" (Circle consult-only); Q1-Q10 "tutte raccomandate" (in
  particular Q7 a, core 3 to the USB stack; Q10 a, Opus at Gates 2-3 of P1-P3); N1-N7 "a: tutte raccomandate
  (Recommended)"; R0566 "a: D1 a, D2 a (Recommended)"; ADR-0088 and ADR-0034 A2 RATIFIED; ADR-0089 RATIFIED
  2026-11-23 with D1 a ("a: ratifico (D1 a) (Recommended)", texts at 3d080566); "dobbiamo ridurre al minimo e
  all'essenziale i run sulla board"; "ok avvia automaticamente e non chiedermi conferma"; "Ok parallelizza tutto il
  possibile".

0.2 The sources (pins in docs/gate0/sources_r0568.md).
  - xHCI 1.2c (Intel 868295) [PRIMARY], read with the VL805 an xHCI 1.0 controller (ADR-0088 S1: "a 1.1 or 1.2
    feature is used only behind the capability bit that announces it").
  - USB 2.0 (the usb.org package of 2025-06-03) chapters 7.1.7, 9 and 11 and both errata [PRIMARY]; R0566 read
    chapters 9 and 11; this record re-reads the parts P3 builds on, page by page.
  - The four package files ADR-0088 S1 owes before P3's Gate 2 (the LPM ECN and its errata, the IAD ECN, the
    TEST_MODE ECN): READ COVER TO COVER here and dispositioned (sources_r0568.md §2). None changes what P3 must do
    except one parser rule (IAD: skip type 0x0B by bLength). The owed row of ADR-0088's Register is DISCHARGED at this
    Gate 0, subject to Gate 2's acceptance.
  - HID 1.11 [PRIMARY]: two facts only (the class Get_Descriptor request, §7.1.1; the default idle rates, §7.2.4).
  - DDI 0487 M.d [PRIMARY for the Arm architecture, Manifest §4.3.1]: D12.2.3 "Event streams", extracted here.
  - USB 3.2 Revision 1.1 (usb.org, June 2022), section 8.9 "Route String Field" [PRIMARY-CAND]: FETCHED AND PINNED,
    NOT ADMITTED. xHCI 1.2c defines the Slot Context's Route String only by reference: "The format of the Route String
    is defined in section 8.9 the USB3 specification" (p.408, X1). No admitted source carries the format. ADR-0088 S5:
    every source not named "needs asking". Question D1 to Francesco (domande.md).
  - The S2 lineage [HYP] (rpi-6.12.y xhci-pci.c at dcc3a57b, through R0566's notes): the VL805 quirks only.
  - The Raspberry Pi documentation [VENDOR] at 97485d97: "The USB 2.0 lines on all four ports are connected to a
    single USB 2.0 hub within the VL805" (usb-bus-on-raspberry-pi.adoc:34, sha256 b5ee38f0...); "1200mA total across
    all ports" for the Pi 4 (same file, the power table).

0.3 Spot checks of the subagents' citations (by the session, against the text layers): xHCI p.66 "Hub TT Split
  transactions are automatically managed by the xHC without software intervention"; p.409 the Parent Hub Slot ID
  sentence; p.420 Table 6-12's FS/LS Interrupt row "1 - 255 ms. bInterval * 1ms.113 3-10" and footnote 113; p.184's
  CErr rule; p.300's "USB2 protocol ports never fail the bus reset sequence"; p.85 the hub-field rule (read whole by
  the session, section 1.3); p.77-78 §4.3.5 (read whole by the session); USB 2.0 p.452 "If the hub is not configured,
  the hub's response to this request is undefined"; p.178 TATTDB; the 12/07/2000 erratum on the hub's bInterval
  0CH. All present at the cited places.


1. THE RESEARCH RECORD
---------------------

1.1 The enumeration sequence (USB 2.0 ch. 9; xHCI 1.2c §4.3, §4.6)

  The bus view [PRIMARY, USB 2.0]:
  E1.1  Device states: Attached, Powered, Default, Address, Configured, Suspended (§9.1.1, Table 9-1, PDF p.269). A
        powered device "must not respond to any bus transactions until it has received a reset from the bus"
        (§9.1.1.3, p.270). ESTABLISHED.
  E1.2  Enumeration (§9.1.2, p.271-272): the hub reports the change on its status change pipe; the host queries the
        hub; "the host then waits for at least 100 ms to allow completion of an insertion process and for power at
        the device to become stable. The host then issues a port enable and reset command to that port"; after reset
        the device is in Default and answers at address 0; the host assigns an address, reads the device descriptor,
        reads the configurations, assigns one. Detach "disables the port". The text numbers the steps loosely (step 6
        reads at the default address, after step 5 assigns). ESTABLISHED, with the looseness recorded.
  E1.3  Timing the host owns: TATTDB, debounce, at least 100 ms, restarted by a disconnect (§7.1.7.3, p.178, X10);
        TRSTRCY, 10 ms reset recovery (§9.2.6.2, p.274; §7.1.7.3 p.179); SET_ADDRESS: the device completes the status
        stage within 50 ms, then "is allowed a SetAddress() recovery interval of 2 ms" (§9.2.6.3, p.274); standard
        request limits: no data stage 50 ms, first IN data packet 500 ms, each later packet 500 ms, status 50 ms after
        the last data packet, 5 s for any command (§9.2.6.4, p.274; Table 7-14 p.217); HUB class requests are stricter,
        50 ms each (§11.24.1, p.447). xHCI leaves these intervals to software: "Software shall be responsible for
        timing the SetAddress() 'recovery interval'" (p.102); "... for timing the Reset 'recovery interval'" (p.118).
        ESTABLISHED.
  E1.4  Requests (§9.3, Table 9-2, p.276; §9.4, Tables 9-4, 9-5, 9-6, p.279-280): GET_DESCRIPTOR 6 (wValue = type << 8
        | index; a short descriptor ends with a short packet; a longer one is cut at wLength, §9.4.3, p.281-282),
        SET_ADDRESS 5 (the device changes address only after the status stage, §9.4.6), SET_CONFIGURATION 9 (0 returns
        to Address, §9.4.7), GET_STATUS 0, CLEAR_FEATURE 1 (ENDPOINT_HALT 0 resets the toggle, §9.4.5), SET_FEATURE 3.
        An unsupported request is answered by STALL "in the Data or Status stage", and "does NOT cause the optional
        Halt feature on the control pipe to be set" (p.280). ESTABLISHED.
  E1.5  Descriptors: bMaxPacketSize0 "only 8, 16, 32, or 64 are valid" (Table 9-8, p.289-291); LS 8, HS 64, FS one of
        the four (§5.5.3, p.67); "The host will read the first eight bytes of the device descriptor. The device always
        responds with at least these initial bytes in a single packet" (§5.5.3, p.67). The configuration request
        returns the configuration with all its interface, endpoint and class descriptors (wTotalLength, Table 9-10,
        p.293-294); a descriptor shorter than its defined length "is invalid and should be rejected", a longer one is
        walked by "the length returned rather than the length expected" (§9.5, p.288-289): the parse walks by bLength
        and skips every type it does not know. ESTABLISHED. The IAD ECN adds type 0x0B, "ignored by system software" on
        older hosts (sources_r0568.md §2.3). ESTABLISHED.

  The controller view [PRIMARY, xHCI 1.2c]:
  E1.6  A USB2 root port at attach goes to Disabled with CCS = CSC = 1 (§4.3, p.71); "After an attach event, the PED
        and PR flags shall be '0' and the PLS field shall be '7' (Polling)" (p.72); software "shall enable the port by
        resetting the port (writing a '1' to the PORTSC PR bit) then waiting for a Port Status Change Event due to the
        assertion of Port Reset Change (PRC)" (p.72); at the end PR = 0, PED = 1, PRC = 1 (§4.19.1.1, p.274-276);
        "USB2 protocol ports never fail the bus reset sequence" and Port Speed is valid only after PR falls to 0
        (§4.19.5, p.300). The xHC times the root port's reset itself ("PR remains set until reset signaling is
        completed by the root hub", p.373); no TDRST figure is given to software. ESTABLISHED.
  E1.7  Enable Slot, then wait for its completion "before issuing any more commands to the slot" (§4.3.2, p.75).
        Input Context zeroed, A0 = A1 = 1; Slot Context: Route String and Root Hub Port Number topology-defined,
        Context Entries 1, Speed of the port; EP0 context: type Control, Max Packet Size by speed, CErr 3, DCS 1,
        TR Dequeue Pointer = ring start; Output Device Context zeroed, its address in DCBAA[slot]; then Address Device
        (§4.3.3, p.75-76). "To access a device attached directly to a Root Hub port, the Route String shall equal '0'"
        (footnote 8). ESTABLISHED.
  E1.8  Address Device with BSR = 0: the xHC issues SET_ADDRESS, Enabled -> Addressed; with BSR = 1 it does not
        (Enabled -> Default), and a later BSR = 0 completes it (§4.3.4, p.76-77; §4.5.3.4, p.88). "Software shall not
        transition more than one Device Slot to the Default State at a time" (p.86). A USB Transaction Error from
        Address Device "may be due to a Stall ... Software should issue a Disable Slot Command ... then an Enable Slot
        Command" (p.102), with ClearTTBuffer to the TT for a device behind one (p.102). ESTABLISHED.
  E1.9  EP0's Max Packet Size: "For LS, HS, and SS devices; 8, 64, and 512 bytes, respectively, are the only packet
        sizes allowed" (p.72); FS starts at 8 (§6.2.3.1, p.417), software reads the first 8 bytes of the device
        descriptor and, if bMaxPacketSize0 differs, issues Evaluate Context with A1 (p.74). ESTABLISHED.
  E1.10 Configuration (§4.3.5, p.77-78, read whole): software "shall successfully complete a SET_CONFIGURATION request
        ... and a Configure Endpoint Command for the slot with the matching Endpoint Context configuration"; "If the
        Configure Endpoint Command is not successful, undefined behavior will result if software issues a
        SET_CONFIGURATION request to the device"; "After the Configure Endpoint Command and SET_CONFIGURATION request
        complete successfully, software may schedule TDs". The text fixes no order beyond the undefined-behaviour
        sentence (see the hub conflict, 1.2 E2.9). Tier by tier: "software shall fully initialize the hubs and TTs of
        each tier of the USB topology before proceeding to the next tier, starting at the Root Hub" (p.74).
        ESTABLISHED.
  E1.11 Commands (§4.6, p.91-131; the table in the xHCI subagent's report, re-read at the pages): No Op, Enable Slot,
        Disable Slot (endpoints Stopped or idle and outstanding events received first; DCBAA entry cleared after, p.97-
        98), Address Device, Configure Endpoint (A0 = 1, A1 = D0 = D1 = 0, Drops before Adds; p.102-113, p.412),
        Evaluate Context (A0 evaluates only Interrupter Target and Max Exit Latency, §6.2.2.3 p.412; EP0's Max Packet
        Size through A1, §6.2.3.3 p.417), Reset Endpoint (Halted -> Stopped; TSP bit 9, p.115-118, p.453), Stop
        Endpoint, Set TR Dequeue Pointer (Stopped or Error only, p.126-129), Reset Device. "The xHC shall generate a
        Command Completion Event for every command"; "Software shall be responsible for all command timeouts"; "Software
        shall not ring the doorbell of an endpoint that has a state modifying command pending" (p.91-93). The command
        doorbell is DB 0 target 0 (§4.6.1, p.92; Table 5-43, p.396). ESTABLISHED.

  The sequence P3 adopts (each step's source above; [CONV] where a choice is made):
    root port: PP (only if HCCPARAMS1.PPC = 1, then 20 ms, p.371) -> PR = 1 -> PSC event with PRC -> clear PRC (RW1C,
    PED written 0) -> speed from PORTSC -> Enable Slot -> Address Device BSR = 0 [CONV: one command; BSR = 1 adds a
    state P3 does not need, xHCI allows both] -> 2 ms -> GET_DESCRIPTOR(device, 8) -> Evaluate Context if FS and
    bMaxPacketSize0 != 8 -> GET_DESCRIPTOR(device, 18) -> GET_DESCRIPTOR(configuration, 9), then wTotalLength [CONV:
    capped at one 4 KiB page; a longer configuration is logged and refused] -> the parse -> the configuration (1.2
    E2.9 for a hub; for any other device: Configure Endpoint, then SET_CONFIGURATION(first bConfigurationValue)
    [CONV: the first configuration, as every HID device of today has one]) -> the device is in the tree. One device
    at a time at the default address (E1.8).

1.2 The hub driver (USB 2.0 ch. 11)

  E2.1  Identity: bDeviceClass 09h (§11.23.1, p.436); bDeviceProtocol 0 a FS hub, 1 a HS hub with a single TT, 2 a HS
        hub with multiple TTs, whose interface 0 has alternate 0 (protocol 1, single TT) and alternate 1 (protocol 2)
        (p.435, p.443; the 12/07/2000 erratum makes GET/SET_INTERFACE standard for it). ESTABLISHED.
  E2.2  The status change endpoint: interrupt IN, wMaxPacketSize implementation-dependent, the only endpoint the
        configuration returns (p.445); its bInterval was FFh in the base text for every set and the 12/07/2000 erratum
        changes the high-speed value to 0Ch, "2^(12-1) or 256ms ... compliance testing will accept values in the range
        of 0CH to 10H (12-16) or FFH for some time" (errata p.15; X11). FFh is illegal for high speed by §9.6.6. P3
        maps a high-speed hub's FFh to 0Ch [CONV, from the erratum's own transition rule]. ESTABLISHED (the values);
        the mapping is a convention.
  E2.3  The hub descriptor, type 29h (§11.23.2.1, Table 11-13, p.445-446): bNbrPorts; wHubCharacteristics D1:D0 power
        switching (00 ganged, 01 per port, 1x none on 1.0 hubs), D2 compound, D4:D3 over-current mode, D6:D5 TT think
        time (00 8, 01 16, 10 24, 11 32 FS bit times), D7 indicators; bPwrOn2PwrGood in 2 ms units, "how long to wait
        before accessing a powered-on port"; bHubContrCurrent; DeviceRemovable and PortPwrCtrlMask, variable length
        by bNbrPorts. GetHubDescriptor (§11.24.2.5, p.452): "If wLength is larger than the actual length of the
        descriptor, then only the actual length is returned"; "If the hub is not configured, the hub's response to
        this request is undefined." ESTABLISHED.
  E2.4  The class requests and codes (Tables 11-15, 11-16, 11-17, p.448-450): ClearPortFeature 0x23/1,
        SetPortFeature 0x23/3, GetPortStatus 0xA3/0 (four bytes), GetHubDescriptor 0xA0/6, ClearTTBuffer 0x23/8,
        ResetTT 0x23/9; selectors PORT_CONNECTION 0, PORT_ENABLE 1, PORT_SUSPEND 2, PORT_OVER_CURRENT 3, PORT_RESET 4,
        PORT_POWER 8, PORT_LOW_SPEED 9, C_PORT_CONNECTION 16, C_PORT_ENABLE 17, C_PORT_SUSPEND 18,
        C_PORT_OVER_CURRENT 19, C_PORT_RESET 20, PORT_TEST 21, PORT_INDICATOR 22. The LPM errata re-issues Table 11-16
        with the same codes for these and 10, 11, 12 added (sources_r0568.md §2.2). ESTABLISHED.
  E2.5  Port power (§11.11, p.363-364; §11.5.1.2, p.340): a non-zero SetConfiguration puts every port in Powered-off;
        "If a hub implements power switching, no power is provided to the downstream facing ports while the hub is not
        configured" (§11.13, p.368); in a gang, PORT_POWER on one port powers the gang but does not move the other
        ports out of Powered-off (§11.11.1). So the host sends SetPortFeature(PORT_POWER) to every port, whatever the
        mode, then waits bPwrOn2PwrGood x 2 ms. ESTABLISHED.
  E2.6  Port status (§11.24.2.7, Tables 11-21, 11-22, p.454-459): wPortStatus bits 0 connection, 1 enable, 2 suspend,
        3 over-current, 4 reset, 8 power, 9 low speed, 10 high speed ("Full- or High-speed Device Attached" by the
        erratum), 11 test, 12 indicator; wPortChange bits 0-4 the C_ bits. Speed: bit 9 = LS; else bit 10 = HS; else FS
        (§11.12.6, p.368). Bit 5 is PORT_L1 / C_PORT_L1 under the LPM ECN, reachable only after a
        SetAndTestPortFeature(PORT_L1) the host never sends; P3 masks it (sources_r0568.md §2.1). ESTABLISHED;
        the speed is read after C_PORT_RESET [CONV: the two texts disagree on when the LS bit is meaningful, p.455 vs
        p.457; after reset both hold].
  E2.7  Reset (§11.5.1.5, p.341; §11.24.2.13, p.463-465): "When the reset signaling is complete, the hub sets the
        C_PORT_RESET status change and immediately enables the port"; the hub times it, "nominally 10 ms to 20 ms";
        PORT_ENABLE "may be set only as a result of a SetPortFeature(PORT_RESET) request" (p.456). Then TRSTRCY 10 ms.
        ESTABLISHED.
  E2.8  Change reporting (§11.12.1-11.12.4, p.364-367): the status change endpoint NAKs while no change bit is set;
        change bits "remain set until cleared directly by the USB System Software through a ClearPortFeature()
        request or by a hub reset. While a change bit is set, the hub continues to report a status change when
        polled"; bit 0 = the hub, bit n = port n, rounded up to bytes. ESTABLISHED.
  E2.9  THE ORDER CONFLICT FOR A HUB, AND ITS RESOLUTION. xHCI: the hub fields (Hub, Number of Ports = bNbrPorts, TTT,
        MTT) "shall be initialized by the xHC by the first Configure Endpoint Command to transition the Slot from the
        Addressed to the Configured state. To change the Output Slot Context hub related fields, a Slot must first be
        transitioned through the Enabled or Default state" (p.85, read whole by the session; X3), and Evaluate Context
        cannot set them (§6.2.2.3, p.412). So the first Configure Endpoint must already carry bNbrPorts and TTT, which
        are in the hub descriptor. USB 2.0: the hub descriptor read from an unconfigured hub is undefined (p.452). And
        xHCI's one ordering sentence speaks only of a FAILED Configure Endpoint before SET_CONFIGURATION (p.78).
        Resolution adopted, the one reading that obeys all three texts [INF]: (1) SET_CONFIGURATION(1) to the hub,
        with the slot Addressed and only EP0 enabled (no text forbids it; only the failed-CE case is undefined); (2)
        GetHubDescriptor (now defined); (3) Configure Endpoint with A0 (Hub = 1, Number of Ports, TTT, MTT = 0) and the
        status change endpoint; (4) if (3) fails, SET_CONFIGURATION(0) and the hub is logged and abandoned (the
        "undefined" sentence cannot then apply: no request is issued after the failure but the deconfigure). Board
        check: H21 (section 1.7).
        Recorded, not admitted: the session's research notes (outside the repository, R0566) saw one implementation set
        the hub fields by Evaluate Context; that is outside ADR-0088 S2's three subjects and is neither cited for a
        fact nor followed. The primary text is.
  E2.10 The transaction translator (§11.14.1, p.370-372; §8.4.2.2, p.230-231): the host converts LS/FS transfers into
        split transactions to the TT; the start-split carries the hub's address and the port; "A single TT hub
        implementation may ignore the port field". xHCI: "Hub TT Split transactions are automatically managed by the
        xHC without software intervention" (§3.4, p.66, X2); "The xHC uses the Parent Hub Slot ID to obtain the hub's
        address ... A Parameter Error shall be generated for the offending TD if the Hub flag = '0'" (§4.3.7, p.81).
        Software's duties: the Slot Context fields (1.3); ClearTTBuffer after a halted CONTROL or BULK pipe behind a TT
        (§11.17.5, p.400; xHCI p.116), "only defined for non-periodic endpoints", wIndex 1 for a single TT, wValue
        endpoint number 3:0, device address 10:4, type 12:11, direction 15 (§11.24.2.3, p.451-452); no Soft Retry
        behind a TT (xHCI p.118). TT think time is a scheduling budget the host includes (§11.18.2, p.401), which the
        xHC applies from TTT [INF from p.66 and p.410]. ESTABLISHED.
  E2.11 Single TT for P3 [CONV]: a multiple-TT hub is left in alternate 0 (single TT, its default), MTT = 0 in every
        child, no SET_INTERFACE. Three low-bandwidth HID devices need no per-port TT; the xHCI rule "Software shall
        issue a Set Interface request to select the Multi-TT interface of the hub prior to issuing any transactions"
        (p.85) applies only when MTT = 1 is chosen.

1.3 The Slot Context: route, root port, parent hub, TT fields (xHCI §6.2.2, p.408-413)

  E3.1  Layout (p.408-411) [PRIMARY]: dword 0 Route String 19:0, Speed 23:20, MTT 25, Hub 26, Context Entries 31:27;
        dword 1 Max Exit Latency 15:0, Root Hub Port Number 23:16, Number of Ports 31:24; dword 2 Parent Hub Slot ID
        7:0, Parent Port Number 15:8, TTT 17:16, Interrupter Target 31:22; dword 3 USB Device Address 7:0 (the xHC's),
        Slot State 31:27 (0 Disabled/Enabled, 1 Default, 2 Addressed, 3 Configured). 32 bytes, or 64 with
        HCCPARAMS1.CSZ = 1 (p.352). ESTABLISHED.
  E3.2  Parent Hub Slot ID / Parent Port Number (p.409-410): "If this device is Low-/Full-speed and connected through
        a High-speed hub, then this field shall contain the Slot ID of the parent High-speed hub"; both 0 for a HS
        device or one on a root port; footnote 108: the parent is "the hub whose downstream facing port isolates the
        High-speed signaling environment from the Low-/Full-speed signaling environment". For the topology of this
        board (H12, H15; [VENDOR] usb-bus-on-raspberry-pi.adoc:34) every keyboard, mouse and joystick has the internal
        hub as parent HS hub and its port on that hub as Parent Port Number; behind an external FS hub on the internal
        hub the parent is still the internal hub and the port is the internal hub's port. ESTABLISHED (the rule); the
        topology is [HYP] until S1/S2.
  E3.3  MTT (p.408): 1 for a LS/FS device behind an MTT-enabled parent; 0 here (E2.11). TTT (p.410): 0-3 = 8/16/24/32
        FS bit times, 0 for anything that is not a HS hub. Hub, Number of Ports, TTT only by the first Configure
        Endpoint (E2.9). ESTABLISHED.
  E3.4  Root Hub Port Number (p.409): "identifies the Root Hub Port Number used to access the USB device", 1..MaxPorts;
        "the Route String does not include the Root Hub Port Number" (p.75); every device behind the internal hub
        inherits root port 1 [HYP H12]. ESTABLISHED (the rule).
  E3.5  Route String: xHCI requires it "for all USB devices, irrespective of their speed" (p.408) and "required to be
        accurate for all devices, including USB 2 devices. These values allow the xHC to know where hubs are in the
        topology" (§4.19.9, the implementation note "SSP Scheduling with Legacy Drivers", p.305, X4); it may not be changed after the first Address Device (p.85
        note). Its FORMAT is only referenced: "defined in section 8.9 the USB3 specification" (p.408, X1); footnote 106:
        "If HS or FS hub in the path supports more than 14 ports the associated Route String Port field shall be set to
        15". The USB3 text [PRIMARY-CAND, not admitted, X5]: "a concatenation of the downstream port numbers (4 bits per
        hub) for each hub traversed"; Figure 8-32 orders the fields Hub@Tier5 ... Hub@Tier1 from the most to the least
        significant, so the hub on the root port uses the least significant 4 bits; a field of 0 targets the hub
        itself; "limiting the maximum number of ports a hub may support to 15". So a device on internal-hub port p has
        Route String p, and one on port q of an external hub on internal-hub port p has (q << 4) | p. HYPOTHESIS until
        Francesco admits the text (question D1) or the board answers (H20).
        The same five fields carry the depth rule: "the maximum number of tiers allowed is seven (including the root
        tier) ... five non-root hubs maximum" (USB 2.0 §4.1.1, p.44). P3 refuses a sixth hub in a path [CONV].
  E3.6  Speed in the Slot Context: "Defined by downstream facing port attached to the device" (§4.5.2, p.84) - the root
        port's PORTSC speed, or the hub port's LS/HS bits for a device behind a hub. Port speed IDs when PSIC = 0: 1 FS,
        2 LS, 3 HS (Table 7-13, p.485) [PRIMARY]; the VL805's own PSI values [HYP H12].
  E3.7  Device slot states (§4.5.3, p.85-90) as E3.1. Disable Slot after detach (§4.4, p.82).

1.4 Interrupt endpoints and their intervals

  E4.1  The endpoint descriptor (§9.6.6, Table 9-13, p.297-301): bEndpointAddress bit 7 direction, 3:0 number;
        bmAttributes 1:0 = 11 interrupt; wMaxPacketSize 10:0 (12:11 extra transactions, HS only); bInterval: "For
        full-/low-speed interrupt endpoints, the value of this field may be from 1 to 255" ms; HS: 2^(bInterval-1)
        microframes, 1 to 16. Limits: LS interrupt <= 8 bytes, FS <= 64, HS <= 1024 (§5.7.3, p.76-77). Recorded
        inconsistency: §5.7.4 (p.79) limits low speed to 10-255 ms, Table 9-13 allows 1-255; P3 accepts 1-255 from any
        LS/FS device [CONV: the tolerant reading; the xHC's Interval floor of 3 (1 ms) bounds the rate anyway].
        ESTABLISHED.
  E4.2  The Endpoint Context (§6.2.3, p.413-420): EP Type 7 = Interrupt IN, 4 = Control (Table 6-9, p.415); Interval
        is the exponent of 125 us; for FS/LS interrupt the period is bInterval ms, "valid Interval range 3-10", and
        footnote 113: "software shall round the computed value of Endpoint Context Interval field down to the nearest
        base 2 multiple of bInterval * 8" (p.420, X6), i.e. Interval = floor(log2(bInterval x 8)) clamped to 3..10; HS
        interrupt Interval = bInterval - 1, 0..15. Max Burst 0 for every LS/FS endpoint (p.418); Mult 0; CErr 3 and "not
        ... '0' when the Slot Context Speed field indicates a Full- or Low-speed device" (p.184); Max ESIT Payload = Max
        Packet Size x (Max Burst + 1) (p.236); Average TRB Length > 0 (p.416), 8 for control (p.417); DCI = 2 x number
        + direction (IN = 1), EP0 = 1 (§4.5.1, p.84); doorbell target = DCI, only after the Configure Endpoint that
        enables it has completed (p.396). Max ESIT Payload Hi, LEC, CIC/CIE are 1.1+ fields, left 0. ESTABLISHED.
        Worked values [INF, arithmetic]: a keyboard's bInterval 10 -> 80 -> Interval 6 (8 ms); 1 -> 3 (1 ms); 255 ->
        2040 -> 10 (128 ms, the clamp); the internal hub's status endpoint 0Ch (HS) -> 11 (256 ms).
  E4.3  Transfers on them (§6.4.1.1, p.428-430): one Normal TRB per transfer, IOC, ISP, Length = wMaxPacketSize; the
        Transfer Event gives the residual length, the completion code, the slot and endpoint (§6.4.2.1, p.439-441).
        The device NAKs while it has nothing to send, so no event arrives until it does [INF from §11.12.1's hub case
        and HID's idle rates]. HID 1.11 §7.2.4 (p.63): "The recommended default idle rate (rate when the device is
        initialized) is 500 milliseconds for keyboards (delay before first repeat rate) and infinity for joysticks and
        mice" - so at S2 a keyboard may report every 500 ms untouched, a mouse or joystick only when moved [PRIMARY for
        the recommendation; the devices' actual behaviour HYP].
  E4.4  What P3 schedules [CONV]: one outstanding Normal TRB on each hub's status change endpoint (the hot-plug path)
        and on the first interrupt IN endpoint of each HID interface (class 3), re-armed on each completion; P3 counts
        completions and keeps the last length and completion code, and decodes nothing (the decode is P4/P5's). This
        puts the periodic split path through the TT (U5) on the board at S2, two releases before the keyboard needs
        it, at the cost of one ring and one buffer page per HID interface.
  E4.5  The HID report descriptor (HID 1.11 §7.1.1, p.59): Get_Descriptor with bmRequestType 10000001, wValue = 0x22 <<
        8, wIndex = the interface number, wLength from the HID descriptor's wDescriptorLength [PRIMARY]. P3 requests it
        once per HID interface and logs its length and a checksum only [CONV], because U7 (the Competition Pro, which
        "DROPS OFF THE BUS the moment the host asks for its HID report descriptor" on the Pico, am_pad_quirk.h:7-12
        [REPO]) is P3's board row: if the device detaches within 1 s of the request, the worker records "dropped after
        report descriptor" against its VID:PID and does not ask again in that boot.

1.5 Hot-plug and Port Status Change events

  E5.1  Root ports: a Port Status Change Event (type 34, Port ID in dword 0 bits 31:24, p.443) on a 0 -> 1 of the ORed
        change bits; "Port Status Change Events for a port are blocked until all status change bits are cleared";
        "System software shall acknowledge status change(s) by clearing the respective PORTSC status change bit(s)";
        no ordering against PORTSC reads or Transfer Events (§4.19.2, p.292-294). PORTSC: CSC 17, PEC 18, OCC 20, PRC
        21, PLC 22 RW1CS; PED 1 RW1CS ("A port may be disabled by software writing a '1'"); PR 4 RW1S; PP 9; speed
        13:10 (§5.4.8, p.370-380). No explicit "preserve bits" warning exists, but writing back what was read clears
        the change bits and, through PED, disables the port; "when software writes this bit [PED] to a '1', it shall
        also write a '0' to the PR bit" (p.372). Rule adopted [CONV from those]: every PORTSC write is (read & PRESERVE)
        | intended, where PRESERVE keeps PP and the RWS fields and drops PED and every RW1C/RW1S bit, then the one bit
        intended. Software writes PORTSC only with HCH = 0 (p.371). ESTABLISHED (the rules).
  E5.2  Hubs (E2.8): the status change endpoint's bitmap -> GetPortStatus(n) -> ClearPortFeature(C_PORT_CONNECTION)
        (and every other C_ bit set) -> on a connect: debounce at least 100 ms, restarted if the port disconnects within
        it (TATTDB, §7.1.7.3, p.178; §11.8.2, p.359: "The USB System Software is required to 'debounce' the connection")
        -> reset -> enumerate; on a disconnect: the port is disabled (§9.1.2, p.272), the device and, for a hub, every
        device below it are removed. ESTABLISHED.
  E5.3  Removal on the controller (§4.4, p.82): "After the detection of a detach, system software shall disable the
        Device Slot ... by issuing a Disable Slot Command"; Transfer Events for the gone device may arrive after the
        change (p.293); Disable Slot wants endpoints Stopped or idle and events received (p.97), and "Any pending events
        not already posted to an Event Ring may be aborted" (p.98). The spec does not say whether Stop Endpoint must
        precede Disable Slot for a vanished device [silent]. P3 [CONV]: Stop Endpoint on each running endpoint (a
        Context State Error answer is accepted), then Disable Slot, then DCBAA[slot] = 0 and the slot's pages zeroed and
        cleaned; every later event naming the slot is counted and dropped. ESTABLISHED (the rules), the order a
        convention.
  E5.4  The root port of the internal hub: its disconnect is not expected [INF]; if it happens, the whole tree is
        removed and the root port is re-enumerated on its next connect.
  E5.5  USB 3 root ports (2-5, [HYP H12]): out of scope (Roadmap §9B). A change on them is logged, its change bits
        cleared, nothing else.

1.6 Error recovery

  E6.1  "All Transfer Ring error conditions force the state of the associated endpoint to Halted" (§4.10.2, p.176); a
        TRB Error goes to Error (p.149). CErr counts transaction errors, reloaded on success; Stall, Babble and Data
        Buffer Error do not decrement it (§4.10.2.7, p.183-184). Codes (Table 6-90, p.466-469): 1 Success, 3 Babble, 4
        USB Transaction Error, 5 TRB Error, 6 Stall, 13 Short Packet, 19 Context State Error, 21 Event Ring Full, 23
        Missed Service, 26 Stopped, 27 Stopped - Length Invalid, 36 Split Transaction Error. ESTABLISHED.
  E6.2  Reset-a-pipe (p.116-118): Reset Endpoint (TSP = 0) -> ClearTTBuffer if control or bulk behind a TT ->
        ClearFeature(ENDPOINT_HALT) to the device (for a stalled non-control endpoint) -> Set TR Dequeue Pointer (for a
        control endpoint, to a Setup TD) -> doorbell. A control STALL is a Request Error, not a halt of the device's EP0
        (USB 2.0 p.280): no ClearFeature there. ESTABLISHED.
  E6.3  The VL805 quirks, designed around [HYP, rpi-6.12.y xhci-pci.c:464-473 at dcc3a57b, through R0566's notes;
        ADR-0089 D7.6]: EP_CTX_BROKEN_DCS - the DCS written back in the endpoint context is wrong, so P3 never takes
        the cycle state from the Output Endpoint Context: the worker knows each ring's producer cycle and uses it in
        every Set TR Dequeue Pointer; AVOID_DQ_ON_LINK - no dequeue pointer is ever set to a Link TRB: the worker
        advances past it (toggling the cycle if the Link toggles); TRB_OVERFETCH - the controller reads past a segment's
        end, so every ring is 128 TRBs (2 KiB) in its own zeroed 4 KiB page and the upper half is never written
        [CONV]; VLI_HUB_TT_QUIRK - below firmware 0x0138C0, a CONTROL or BULK TD for a FULL-speed device directly behind
        the internal hub, added to an idle ring late in a frame, can babble at the TT; the downstream driver waits
        while MFINDEX & 7 says the last microframe (the exact condition re-read at the pin at Gate 1). P3 honours it
        only when w50 (H9a, read at S1) is below 0x0138C0, before the doorbell of such a control TD, bounded at 200 us
        [CONV]; MFINDEX is the Runtime register at offset 0 (§5.5.1, p.390) [PRIMARY]. rpi-eeprom's notes: VL805
        firmware 138C0, "fix for handling of split transactions", default from 2023-01-18 [VENDOR].
  E6.4  Timeouts [CONV, inside E1.3 and xHCI p.91, p.94, p.194]: each command 100 ms, after which the command is
        aborted (CRCR.CA) and the controller treated as DEAD if CRR does not fall within 5 s (p.94: "longer than 5
        seconds ... assert HCRST", which P3 does not do: R-USB-REINIT); each control transfer 500 ms per data stage and
        5 s overall, then Stop Endpoint and Set TR Dequeue Pointer; one retry of an enumeration step, then the device is
        abandoned and logged (it re-enumerates only on a new connect). An Address Device failure: Disable Slot, Enable
        Slot, one retry (E1.8).
  E6.5  The controller DEAD [CONV]: USBSTS read once a second (HSE bit 2, HCE bit 12; HCH bit 0 while running) [PRIMARY
        for the bits, p.363-365]; any 0xFFFFFFFF from an MMIO read; a command timeout per E6.4. Then the worker sets
        R/S = 0 only when ADR-0089 D8.4's guard holds (CNR = 0, HCRST = 0, readable), stops, and publishes DEAD; core
        0, at its next status line, writes the VL805's Command register 0 through configuration space (memory space and
        bus master off), ADR-0089 D8.4's configuration half. No re-initialisation (R-USB-REINIT).
  E6.6  Event Ring Full (code 21, Host Controller Event type 37, p.167-169): the worker has fallen behind; it is counted
        and logged; the next ERDP write empties it.
  E6.7  Over-current (USB 2.0 §11.12.5, p.367-368): affected ports are Powered-off by the hub; recovery is power-cycle
        and re-enumerate. P3 logs it and does not re-power [CONV: no source admits a policy for a Pi socket].

1.7 The hypotheses P3 adds (H1-H17 are ADR-0089's), each with its board check at S2

  | id  | fact | witness | S2 check |
  | H18 | the internal hub: bDeviceClass 9, bDeviceProtocol 1 or 2, bNbrPorts 4 | [VENDOR] usb-bus-on-raspberry-pi.adoc:34 ("a single USB 2.0 hub"; four ports); [INF] | the tree line of the hub |
  | H19 | its wHubCharacteristics (power switching, TTT) and bPwrOn2PwrGood | none | printed |
  | H20 | Route String p for a device on internal-hub port p (USB 3.2 §8.9, PRIMARY-CAND) | X5 | Address Device succeeds and the device answers at its address |
  | H21 | the xHC accepts SET_CONFIGURATION before the hub's first Configure Endpoint (E2.9) | [INF] from three primary texts | the hub's Configure Endpoint completion code 1 and its status endpoint's first event |
  | H22 | the physical sockets map to internal-hub ports 1-4, black and blue alike | [VENDOR] :34 | the port of each device, read against where he plugged it |
  | H23 | the periodic split path works for LS and FS interrupt IN through the internal hub's TT | xHCI p.66 [PRIMARY]; the VL805's TT [HYP] | completion counts > 0 when he moves or presses |
  | H24 | the Competition Pro enumerates on the VL805, and whether it drops on GET_DESCRIPTOR(report) | am_pad_quirk.h:7-12 [REPO], on the Pico only | its tree line and the "dropped" mark (U7) |
  | H25 | the hub's status endpoint bInterval is 0Ch, 10h or FFh | the erratum's range | printed |
  | H26 | the D1 a maintenance extends to Output Device Contexts and transfer buffers (S1 tests the command and event rings only, ADR-0089 H14) | ADR-0089 D4 | every context read back sane; descriptor bytes valid |
  | H27 | VLI_HUB_TT_QUIRK needed iff w50 < 0x0138C0 | [HYP] rpi-6.12.y :30, :471-472; [VENDOR] release notes | w50 printed at init; babble counts |
  | H28 | events arrive with IMAN.IE = 0 and USBCMD.INTE = 0, and IP/EINT latch harmlessly | xHCI p.69 note 7 [PRIMARY]; the latching [INF] from §4.17.5 | IMAN and USBSTS printed once at S2 |
  | H29 | power: three HID devices within the 1200 mA budget | [VENDOR] the power table | no over-current |


2. THE CORE-3 WORKER: THE DESIGN SPACE (against ADR-0074, ADR-0077, ADR-0079/0080, ADR-0084)
------------------------------------------------------------------------------------------

2.1 What exists [REPO]. Cores 1-3 are released by ADR-0074 (EL2 sequence, D3; the MMU join on core 0's tables, D4;
  stacks and records, D7; idle in assembly, D8: "No C, no bl ... from entry to the idle loop", amended for ONE worker
  by ADR-0079 D3 W1-W9 (Denise, core 1) and annotated by ADR-0084 D2 ("One worker per secondary core": the flip worker
  on core 2 with its own rule set F1-F10). ADR-0077 is the substrate's go (2026-10-10) and its tripwire, met at R0542.
  ADR-0079 D1.3 as annotated by ADR-0084: "Core 2 runs the flip worker; core 3 stays idle". smp_entry.S:241-262: the
  core-1 branch (AM_CORES), the core-2 branch (AM_CORES_FLIP), then the wfe loop core 3 runs today; every secondary
  clears the event streams (smp_entry.S:99-107, step 9: "EL1 counter access, no event streams"). DAIF is all 1 on every
  core (SPSR 0x3C5); G-GIC is trigger-only; R-SMP-ASYNC fires only on the first unmask. R-PRES-CORE3 is HELD with core
  3 promised to USB (Q7 a).

2.2 The split of work between core 0 and core 3 (the session's proposal).
  - Core 0, at initialisation only (where R0567's probe runs: after smp_rpi4_release_all, before marker 5, long before
    fc_start closes core 0's mailbox): the PCIe path of ADR-0089 D5 (pcie_rpi4, kept), the notify with its evidence
    rule (D6.2, through the one property function of D6.3), BAR0 placed, the VL805's Command register memory space
    and bus master on - the probe's S0-S8 configuration half - and then ONE release-store of the start word with the
    controller's CPU address, w50 and the evidence verdict. Core 0 never touches the xHCI's MMIO in a P3 image.
  - Core 3: everything of the xHCI from CNR onwards (ADR-0089 D7.4's S8-S11 rebuilt as the worker's start: CNR, HCRST,
    MaxSlotsEn, DCBAA, scratchpad, command ring, ERST, interrupter registers, Run), then the steady state: the event
    ring, the commands, the root port, the hub driver, enumeration, the interrupt IN rings, hot-plug.
  - Why the split here [INF]: the mailbox and the configuration space must be core 0's (ADR-0084 D3; the notify before
    the handover); the xHCI has one owner from Run to power-off, so no ring changes hands across cores; core 0's
    added boot time is the probe's (bounded by ADR-0089's conventions table), and its per-line time is zero.
  - The alternative not chosen: core 0 runs the probe's S8-S11 too and hands a running controller to core 3. It reuses
    exactly what S1 sat, but moves the rings, the command state and the event ring's dequeue across cores at the
    handover, and puts xHCI MMIO on core 0 again; rejected [INF].

2.3 The handover protocol [CONV, ADR-0084 D1.2's shape]. One descriptor word g_usb_ctx, the address of the shared
  block, filled IMMEDIATELY before smp_rpi4_release_all by an address-of expression only (ADR-0081 D2.4's rule); core
  3's assembly reloads it on every pass and never dereferences zero; it then waits for ctl.start (ldar) with yield,
  as the flip worker does (F8's shape). Core 0 fills ctl {xhci_cpu_base, w50, evidence, banner flags} and release-
  stores ctl.start = 1, or = 2 ("no controller": any FAIL of S0-S8, in which case core 3 goes to its idle loop and
  never touches MMIO).

2.4 Polling about once per line, no interrupt, no GIC.
  - The posture [PRIMARY]: "Interrupts are optional. The xHC may be managed by polling Event Rings." (xHCI §4.2, p.69
    note 7); USBCMD.INTE = 0, IMAN.IE = 0; "The Event Interrupt (EINT) and Port Change Detect (PCD) flags are typically
    only used by system software for managing the xHCI when interrupts are disabled" (p.365). Nothing is unmasked on
    any core: G-GIC stays trigger-only, R-SMP-ASYNC does not fire.
  - One poll = one 64-byte line [CONV, ADR-0089 D4.3]: dc civac over the event TRB at the dequeue pointer, dsb, load;
    the event is valid when its cycle bit equals the consumer cycle state (§4.9.4, p.162) and is accepted after two
    equal reads (ADR-0089 D4.3's convention); events are consumed in a batch, ERDP is written once per batch with EHB
    written 1 to clear it (p.394-395), never twice with the same value (p.166). No MMIO read per idle poll. USBSTS once
    a second (E6.5). Event ring: one segment of 128 TRBs (E6.3) [CONV: at most a few events per poll; a full ring
    needs 128 events between two polls].
  - THE PACE: two forms (the Roadmap leaves the choice to this Gate 0, A1):
    (P-a) spin on CNTPCT_EL0 with yield, as the flip worker does (ADR-0084 D1.3): no system-register write, a rule set
          with no msr at all; the core runs flat out between polls.
    (P-b) WFE with the generic timer's event stream on core 3 only [PRIMARY, DDI 0487 M.d D12.2.3, printed D12-7941:
          "can use the system counter to generate one or more event streams, to generate periodic wakeup events as part
          of the mechanism described in Wait for Event"; CNTKCTL_EL1.{EVNTEN, EVNTDIR, EVNTI} "define an event stream
          that is generated from the virtual counter"; "EVNTI selects the counter bit that triggers the event";
          "EVNTDIR selects whether the event is generated on each 0 to 1 transition, or each 1 to 0 transition, of the
          selected counter bit"; X8]. With CNTFRQ = 54,000,000 [OBS: "cntfrq=54000000", releases/R0454_Audio_DMA_
          Delivery/tests/target/07-R0454a3_boot1_ks_target.log:58] and CNTVOFF_EL2 = 0 (smp_entry.S:104), EVNTI = 11
          gives one event per 2^12 ticks = 75.85 us [INF, arithmetic], "one poll per line period or slower" (64 us,
          Roadmap A1). The assembly loop is: bl usb_worker_step; wfe; b loop; the C step returns at once if the counter
          says it is early (spurious wakeups are allowed, ADR-0074 D8.3), so the pace never exceeds one poll per 64 us.
    RECOMMENDED: (P-b), the session's choice under his instruction, ratified with the ADR. Reasons: core 3 sleeps between
    polls instead of spinning, which matters because every sitting reads throttled = 0 and temp_mC (ADR-0084 D3.6) and
    the shipped image already spins core 2 [INF: a spinning A72 draws more than one in WFE; not measured on this board];
    the event stream is per core (CNTKCTL_EL1 is core 3's own register), so cores 0-2 see nothing; it is not an
    interrupt (DAIF stays masked; ADR-0074 D8.3 lists "any generated-timer event stream" as a WFE wake source apart from interrupts [REPO]). Its cost: one msr cntkctl_el1 in core 3's
    assembly entry, which reverses ADR-0074 D3 step 9's "no event streams" for core 3 in USB images only - an amendment
    in ADR-0090's table. (P-a) stays the fallback if Gate 2 refuses the msr. Latency: at most one poll period (76 us)
    against 434 us per packet on today's UART [INF, arithmetic; Roadmap A1].
  - A fault on core 3 halts core 3 only (ADR-0074 D6; smp_layout.h's late area); the machine runs on; core 0 reports
    the worker's state on the status line.

2.5 The memory core 3 owns, under D1 a (ADR-0089 D4: cacheable, explicitly maintained). Three regions, no new memory
  type, no MAIR change, no table split:
  (M1) usb_dma: one static array in the worker unit's .bss, 64 KiB-aligned, below 0xC000_0000 (ADR-0089 D4.4's check),
       4 KiB pages, one structure per page so none crosses PAGESIZE or 64 KiB (Table 6-1, p.403-404) and no cache line
       holds anything else (ADR-0084 D2 F10's lesson): DCBAA (MaxSlotsEn + 1 entries); the Scratchpad Buffer Array and
       its pages (HCSPARAMS2's count, read at S1, H11; reserve 128 pages, refused above, ADR-0089 D7.5); the ERST; the
       command ring; the event ring; and per slot (MaxSlotsEn = 8 [CONV: the internal hub, three devices, an external
       hub and margin]) the Output Device Context, the Input Context, the EP0 ring, one interrupt-IN ring, one buffer
       page (control data and interrupt reports in fixed 64-byte-aligned slots). About 5 + 128 + 8 x 5 = 173 pages,
       692 KiB, in the USB image's .bss only [INF, arithmetic]. ONLY CORE 3 AND THE VL805 TOUCH IT.
  (M2) usb_state: core 3's private Normal memory (the tree, the rings' producer and consumer states, the timers). Only
       core 3 touches it.
  (M3) g_usb_cells: the shared block, Normal WB Inner Shareable, coherent between the cores (ADR-0074 D4.3), one
       writer per 64-byte line (ADR-0079 D2.3): ctl (core 0 writes before start, core 3 reads), stat (core 3 writes:
       state, counters, the worker's stack mark), the log ring (core 3 produces fixed 32-byte records, core 0 consumes:
       SPSC, head and tail in separate lines, release/acquire). No cache maintenance (cores, not DMA).
  The hand-over rules of ADR-0089 D4.3, carried and extended (H26): CPU -> controller, dc cvac over every line written,
  dsb sy, then the MMIO write or doorbell that hands it over (Input Contexts, DCBAA entries, TRBs, the Setup packet's
  data-out); controller -> CPU, dc civac then load before every read of a line the controller may have written (event
  TRBs, Output Device Contexts, IN buffers); a buffer handed to the controller for IN is cleaned and invalidated before
  the doorbell, so no dirty line can later be written back over the controller's data [INF]; the CPU never writes a
  line the controller writes while the controller owns it.

2.6 How it coexists with the machine (rule L on core 0 must not move).
  - Core 0's per-line work: UNCHANGED. Core 0 reads nothing of USB per line (the guest's input is still UART0 in P3;
    the virtual wire is P4, N2 a).
  - Core 0's per-status-line work (once each status period): read stat; print " usb: st=... dev=... ev=... err=..."; drain
    the log ring into the UART only while uart0_tx_room() leaves a reserve, at most 512 bytes a status line [CONV]: the
    UART's 4,096-byte ring drains synchronously when full (uart0.c:44-46, :189-200, g_uart0_tx_stalls), which would
    stall core 0, so the drain never fills it. A device tree of ten lines leaves over two status lines.
  - Core 0's one-off work: the PCIe path and the notify at initialisation (ADR-0089's bounded waits); on DEAD, one
    configuration write at a status line (E6.5).
  - Memory traffic from core 3 [INF]: one line per poll (13,200 a second at 76 us) and the VL805's DMA (an event and a
    few bytes per interrupt completion, at most one per device per Interval, 8 ms for a keyboard) - small against the
    bus process's. MMIO through PCIe: doorbells and ERDP writes per event batch, USBSTS once a second.
  - Shared state: core 3 reads no machine state and publishes nothing at the barrier (A7); it touches no cell of
    Denise's or the flip's; the two existing worker scans must pass unchanged on the USB image.
  - Measured, not assumed: S2 reads rule L on Spooky Town with core 3 live as INFORMATION (the sitting plan), and the
    acceptance reads it at S3 (P6). A rule-L failure at S2 is a finding owed before P4's Gate 2, not a P3 verdict
    [CONV; R-DM-PROBE-L's spirit: a research image's rule L informs].

2.7 The third worker rule set (ADR-0079 D3 shape; the Roadmap: "PCIe and xHCI MMIO yes, the mailbox no"). Proposed
  rules U1-U12, checked on the linked ELF of every USB-host image over the code reachable from the one C entry by
  direct branches (clone suffixes resolved), with mutants, as check_den_worker.sh and check_flip_worker.sh are:
  U1 one worker on core 3: smp_idle gains cmp x21, #3; b.eq smp_usb_worker under its own macro, after the core-2
     branch. U2 the entry is assembly (smp_usb_worker.S): the descriptor wait, the start wait, the one msr of (P-b), the
     loop with exactly one bl (to usb_worker_step) and the one wfe. U3 closed call graph: the worker's units only, plus
     memset/memcpy if used and no outline-atomics (-mno-outline-atomics). U4 neutral include set: no uart0_, am_fb_,
     am_audio_, am_storage_, am_sd_, mmu_, am_pmu_, am_machine, aminds/, no mailbox name. U5 system registers: in C,
     mrs of cntpct_el0 and cntfrq_el0 only, no msr; in the assembly, msr cntkctl_el1 once. U6 no svc, hvc, smc, sev,
     sevl, wfi; wfe only in the assembly loop; no br/blr in C. U7 cache maintenance: dc cvac and dc civac only, only in
     the two maintenance helpers; no ic, tlbi, at, no other dc. U8 no exclusive or LSE instructions (the cells use
     ldar/stlr). U9 no literal or adrp page in 0xFC00_0000-0xFFFF_FFFF (no UART, mailbox, GIC, no root-complex block
     0xFD50_0000): the controller's address comes from ctl only. U10 every adrp-formed address inside {usb_dma,
     usb_state, g_usb_cells} (one past the end allowed); usb_dma 64 KiB-aligned, g_usb_cells' lines whole. U11 never
     prints, never touches the UART, never clears .bss, never runs mmu_enable, never writes DAIF. U12 the stack: the
     static chain and the painted high-water mark each at most 4,096 bytes [CONV] against SMP_STACK_SIZE 16,384.
  Runtime guard [CONV]: the two maintenance helpers and every MMIO accessor check their address against usb_dma and the
  controller window and, if outside, set DEAD instead of touching it.


3. DEPENDENCY ANALYSIS
----------------------

3.1 R0567 (P2; Gate 3 running now, uncommitted work in /home/francesco/aminds-build/r0567-gate0-wt: CMakeLists,
  am_fb_rpi4.{c,h}, main.c, mmu.c, the new pcie_rpi4 and usb_probe units).
  - P3 BUILDS ON R0567: pcie_rpi4 (ADR-0089 D1.2: "P3 may keep pcie_rpi4 by its own ratified text"), the map's two
    Device descriptors (D3, "probe image only" today: P3 widens the condition to its own option), the DMA policy D4 (D1
    a), the notify and its evidence rule (D6), the stop-and-disable (D8.4), and the amended mailbox caller list
    (ADR-0084 D3.5 via ADR-0089 Amends row 1). So P3's Gate 3 must follow R0567's merge to main (rule 4; Roadmap §10
    "Freeze Before Progress"), and R0567 merges only after its sitting S1 and Gate 4.
  - Regions shared at code level (rule 4, serialised integration, the second integrator re-amends): src/hal/rpi4/
    CMakeLists.txt (P3's option and its refusals beside R0567's), mmu.c (the #ifdef condition), main.c (kernel_main's
    init call; ks_on_status's field), am_fb_rpi4.{c,h} (P3 calls R0567's one property function, no new one is planned),
    tests/check_flip_mbox.sh (M1-M3, M9: P3's caller of the property function), tests/r0542_frozen_view.py (R0567 adds
    a twelfth layer; P3 a thirteenth), tests/check_cores_default.sh CD1, tools/check_rpi4_driver_syntax.sh. Plus
    smp_entry.S, check_smp_release.sh R4/R13-R15, which only P3 touches.
  - WHICH P3 CHOICES DEPEND ON WHICH P2 HYPOTHESIS (each unconfirmed until S1 is read):
      H1-H5, H7, H13, H17 (the root complex, its windows, config access, the inbound DMA reach): core 0's whole init
        in P3 (2.2) is R0567's path; a refuted fact here is fixed in P2's corrective release, not in P3.
      H6 (IDs 1106:3483): P3 keeps it as the identity check before start.
      H8, H9a, H9b (the notify form and the w50 evidence): P3 reuses the rule unchanged. If S1 shows one form
        suffices, P3's Gate 1 may fix it (send that form only); if S1 ends "H8/H9b NOT SEPARABLE" or FAIL S7, P3 waits
        for the corrective release. H9a also selects VLI_HUB_TT_QUIRK (H27, E6.3).
      H10 (HCIVERSION 0x0100): P3 is written to 1.0 (no 1.1+ field used); another value is logged, not refused.
      H11 (MaxPorts 5, MaxSlots >= 32, CSZ, scratchpad count, PAGESIZE): MaxSlotsEn 8 needs MaxSlots >= 8; contexts
        sized by CSZ (both handled); the scratchpad reserve sized by S1's count (Gate 1 may shrink 128 pages to it);
        PAGESIZE 4 KiB assumed by the page layout (refused otherwise).
      H12 (USB2 root port 1, IHI = 1, HSO = 1; USB3 ports 2-5): the topology rule "every LS/FS device behind the internal
        hub" and Root Hub Port Number 1 (E3.2, E3.4); P3's code is generic over USB2 root ports, so a different count
        changes values, not the design.
      H14 (D4's maintenance suffices for the command and event rings): P3 extends it to contexts and buffers (H26).
      H15 (the internal hub connects on root port 1 at high speed after Run): P3's first enumeration.
      H16 (board revision): reporting only.
    Also from S1: PORTSC after Run (PP set or not; HCCPARAMS1.PPC) selects whether P3 writes PP (E1.6 / p.371).
  - R0567's open register rows P3 inherits: R-USBP-FWEVID (its outcome decides P3's start rule), R-MMU-LOWPERI (P3 maps
    the same one block), R-SMP-MAPCOUPLE (P3's mmu.c edit FIRES it again; the same mechanical re-check).

3.2 R0561 (held, SIMD Paths; branch r0561-gate3, not merged, needs a rebase on main).
  - R0561 is machine-side (src/machine/am_cia.c, am_chipset.c, am_machine.c, am_memory.c; include/aminds/am_cia.h,
    am_chipset.h) and checks (check_cia_lazy_structure.sh, check_audio_lazy_structure.sh, check_component_
    observation.sh, check_drive_event_closure.sh, check_hash_coverage.sh, check_smp_barrier.sh) and the root
    CMakeLists.txt. P3 touches no machine file. Shared: the root CMakeLists.txt (both register host tests: different
    regions) and possibly tests/check_smp_barrier.sh only if B12 reads a frozen view P3 extends (R0567's spec 10.1
    says B12 reads tests/r0542_frozen_view.py; P3's thirteenth layer is read through it, so the second integrator
    re-checks B12). No semantic overlap: R0561 changes the CIA's timing on core 0; P3 adds nothing to core 0 per line.
  - Rule L: R0561's image (3) would read rule L too; if R0561 is merged first, P3's S2 rule-L information is read on
    that base. Recorded so the two readings are not compared across bases.
  - R0561's rebase already owes rows of R0566's (the two am_keymap.c rows); P3 adds nothing to that list.

3.3 R0569 (Disk Menu long names, at Gate 0 in /home/francesco/aminds-build/r0569-gate0-wt): disjoint in src/ by its
  own record ("disjoint in src/; CMakeLists.txt shared in different regions"); P3's src/hal/rpi4/CMakeLists.txt region
  is the USB option's. Noted, no ordering imposed.

3.4 Model decision (rule 10, recorded once). Q10 a: Opus at Gates 2 and 3 of P1-P3. P3 is new architecture by every
  test of rule 10: a new worker on a new core with a third rule set, a new HAL driver class (xHCI host and hub), an
  amendment of ADR-0074 D3 step 9 (the event stream) and of ADR-0079 D1.3 / ADR-0084 row 1. DECIDED: Gate 2 blind on
  Opus through gate-architecture-review; Gate 3 on Opus through gate-new-mechanism-implementation; Gate 4 on Opus (the
  R0566/R0567 precedent, rule 13: an escalated release's acceptance testing may escalate; the scripted controller
  model is new); Gates 0, 1 and 5 on Sonnet by the policy. This Gate 0 ran on Opus (the deviation above).

3.5 What could make P3 wait beyond R0567's merge: S1's FAIL (a corrective P2 release; its sitting may carry S2, see the
  sitting plan and question D2); his answer to D1 (the Route String's source; without it H20 is built as a hypothesis,
  which Gate 2 may refuse).


4. THE ADR PLAN (outlines; drafted in full at Gate 1)
----------------------------------------------------

4.1 Form. P3's subject is new: a worker on core 3 with its rule set, and an xHCI host and hub driver. The repository's
  precedent (ADR-0088 Form; ADR-0089 Form): a new subject gets a new ADR; the widening of an existing decision is
  amended in place through the new ADR's Amends table (ADR-0089 amended ADR-0084 D3.5 that way; ADR-0086 amended
  ADR-0034 that way). The source admission, if he gives it, is an addendum of the source ruling (ADR-0073 A1, A2
  precedent). So: ONE new ADR, provisionally ADR-0090, and ONE addendum, ADR-0088 A1, only if D1 is answered (a).

4.2 ADR-0090 - Native USB Input's host stack on core 3: the USB worker, its rule set, the xHCI host, the hub driver,
  enumeration and hot-plug (outline)
  Context: R0568 G0 1-2; ADR-0089's ratified path; S1's reading (at Gate 1 if it has sat, else marked pending).
  D1  The HAL units, under src/hal/rpi4/ (ADR-0008, ADR-0034 A2): usb_host.{c,h} (the controller: rings, commands,
      events, contexts, maintenance, doorbells), usb_enum.{c,h} (chapter 9: the enumeration state machine, the
      descriptor parse), usb_hub.{c,h} (chapter 11), usb_worker.{c,h} + smp_usb_worker.S (the step and the entry),
      usb_cells.h (the shared block), usb_host_hw.h (the one seam: MMIO, counter, maintenance; bound to a scripted fake
      on the host, ADR-0089 D1.1's shape). pcie_rpi4 kept (ADR-0089 D1.2). usb_probe: not built in a P3 image (one
      instrument per image), kept in the tree as R0567 left it.
  D2  The option AMINDS_USB_HOST (OFF), macro AM_CORES_USB; needs AMINDS_FLIP_CORE and AMINDS_KICKSTART_ROM; refused with
      AMINDS_USB_PROBE, AMINDS_BOARD_HASH, AMINDS_CORES_K, AMINDS_CORE0_PROBE; banner " usb-host=on"; every default image
      byte-identical (the differential proof, R0566's method).
  D3  The split and the handover (2.2, 2.3).
  D4  The worker rule set U1-U12 and its checker (2.7), with mutants.
  D5  The pace (2.4): (P-b) WFE with the event stream, EVNTI 11; (P-a) recorded as the fallback.
  D6  The memory (2.5): D1 a carried; the hand-over rules extended to contexts and buffers; MaxSlotsEn 8; the page map.
  D7  The controller in steady state (1.1 E1.11, 2.4): rings of 128 TRBs with a toggling Link TRB; one command at a
      time, each with its timeout; the event batch and ERDP; the VL805 quirks (E6.3).
  D8  Enumeration and the hub driver (1.1, 1.2, 1.3): the sequences, the hub order of E2.9, single TT, the Slot Context
      fields, the Route String (by ADR-0088 A1 if admitted, else [HYP] H20), the depth limit, the timings.
  D9  Interrupt endpoints (1.4): the Interval rule, the outstanding TRB per HID interface and per hub, the report
      descriptor request for U7.
  D10 Hot-plug and removal (1.5).
  D11 Error recovery and DEAD (1.6), the no-reinit rule (R-USB-REINIT).
  D12 Reporting: the cells, the log ring, the status-line field, the bounded drain (2.6); the "[USBH]" record grammar
      fixed before the sitting; the sitting's reader on the host.
  D13 The sitting S2 (sitting_plan.md).
  D14 What does not change: src/machine/, include/aminds/, reference/, the Oracle, the guest's input (UART0), the virtual
      wire (P4), cores 0-2's code paths except core 0's init call and status field, every default image.
  Hypothesis register H18-H29 (1.7) beside ADR-0089's H1-H17; conventions table.
  Amends / Annotates (each checked against the text at Gate 1):
    | ADR-0079 D1.3 (as annotated by ADR-0084: "core 3 stays idle") | amendment: core 3 runs the USB worker in USB-host images |
    | ADR-0084 D1.1 ("core 3 stays idle"; Roadmap's "row 1") | annotation, same |
    | ADR-0074 D8.1-D8.2 (C on a secondary: one worker per core, ADR-0084 D2's annotation) | amendment: a third worker, rule set U1-U12 |
    | ADR-0074 D3 step 9 ("no event streams") | amendment, core 3 in USB-host images only (D5) |
    | ADR-0084 D3.5 as amended by ADR-0089 row 1 | amendment: the same init-time caller in a USB-host image |
    | ADR-0089 D3 ("probe image only"), D4 (the DMA structures), D1.2 (pcie_rpi4 kept) | amendment / annotation |
    | ADR-0034 A2.4, the P3 row (ADR-0079 D1.3, ADR-0084 row 1, the third rule set) | annotation: decided by ADR-0090 |
    | ADR-0088 S1, the owed row (the four package files) | annotation: discharged at R0568 Gate 0 (sources_r0568.md §2) |
    | ADR-0074 D4.5 / R-SMP-MAPCOUPLE | annotation: fires again, re-checked |
    | SIMD Paths' R-PRES-CORE3 | annotation: core 3 now runs the USB worker in USB-host images; the row stays HELD |
    | ADR-0008, ADR-0057 | not amended |
  The checks amended where they live: check_smp_release.sh (R4, R13-R15 for core 3's worker), check_cores_default.sh
  CD1, tests/r0542_frozen_view.py (a thirteenth layer), check_flip_mbox.sh (M1-M3, M9), the driver syntax check; new:
  check_usb_worker.sh with usb_worker_scan.py and --selftest.

4.3 ADR-0088 Addendum A1 (only if D1 a): USB 3.2 Revision 1.1, section 8.9 only (8.9-8.9.3, the Route String's
  format), PRIMARY for the xHCI Slot Context's Route String field and for nothing else; pinned (sources_r0568.md
  §3); every other section of USB 3.2 stays "needs asking" (S5). A pointer in ADR-0088 S1's table.

4.4 Not needed: a Manifest change (Q4 a stands); an ADR-0008 amendment; a new memory type (D1 a, ADR-0089 D4.7
  leaves (b) open only to a release that finds the maintenance costly on core 3).


5. THE MINIMAL SITTING PLAN FOR S2: docs/gate0/sitting_plan.md (Italian). One boot. Summary: the USB-host image;
  Spooky Town in DF0 (it runs with no input, so the three devices can leave the Pico); keyboard in a black socket,
  mouse in a blue socket, joystick in the other black socket at power-on; one unplug-and-replug of the joystick into
  the free blue socket during the demo; he moves the mouse, presses keys, moves and fires the joystick; the reader
  reads the tree, the TT path, U7, the hot-plug, rule L as information, throttled and temperature.


6. THE RELEASE DOCUMENT DRAFT: R0568_USB_Enumeration.md.


7. QUESTIONS FOR FRANCESCO: docs/gate0/domande.md (Italian): D1 the Route String's source; D2 batching S2 with a
  corrective S1 by a stacked build. Everything else is the session's under "ok avvia automaticamente e non chiedermi
  conferma", recorded as PROPOSED for his ratification with ADR-0090.


8. THE PROTOCOL'S CHECKLISTS, AS APPLIED (docs/guides/GATE0_RESEARCH_PROTOCOL.md)
  A-i   Searches: xHCI 1.2c for "Route String", "Transaction Translator|TT", "Integrated Hub|tier", "preserve|read/
        modify/write", "timeout|ms", "xHCI 1.1|1.2|Pre-1.1", "MFINDEX", "base 2 multiple" (page lists in X0); USB 2.0
        for the ch. 9/11 section heads, "Hub addr", "Port field", "think time", "Clear_TT_Buffer", "RESET_TT", "TATTDB",
        "RSTRCY", "DSETADDR", "TDRQCMPLTND", "10 ms to 255 ms", "seven tiers"; both errata for every section cited; the
        four package files read whole; HID 1.11 for "Get_Descriptor Request", "idle rate"; DDI 0487 D12 for "Event
        streams"; USB 3.2 r1.1 for "8.9", "Route String Port".
  A-ii  On-topic sources not read: the PCI-SIG texts (unobtained, ADR-0088 S4); USB 3.2 beyond 8.9 (not needed: no
        SuperSpeed in scope); xHCI 1.0 itself (not located, ADR-0088 S1). Implementation sources read only through
        R0566's notes, for the VL805 quirks; the exact VLI_HUB_TT_QUIRK condition is re-read at the pin at Gate 1.
  A-iii No completeness claim on any external tree.
  A-iv  Page counts against text layers: the four package files 29, 8, 5, 3 pages, 0 near-empty; USB 3.2 r1.1 569
        pages, 0 near-empty; xHCI and USB 2.0 as at R0566.
  B-i   Single-source facts: the internal hub on all four sockets (one vendor sentence; checked at S2, H22); the
        Route String's format (one text, not admitted, H20); the hub order (an inference from three primary texts,
        H21).
  B-ii/iii No two hypothesis-grade sources counted as two witnesses.
  B-iv  No earlier resolution reopened: ADR-0089's choices are carried as ratified.
