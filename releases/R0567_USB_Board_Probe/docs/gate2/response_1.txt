R0567 - GATE 2 ATTEMPT 1: THE RESPONSE (revision 2 of ADR-0089 and of the spec)
================================================================================

Date 2026-11-23. Model in force: Opus 5.5 (the release's rule-14 deviation at Gates 0-1; Gate 2's own reviewer was
Opus, as decided). Input: docs/gate2/blind_review_1.md (BLOCKED: B-1, B-2; C-1..C-6; N-1..N-10), read in full.
Every finding is applied; none changes a rule of his (his rules checked: "decisione b", Q1-Q10, N1-N7, R0566 D1 a /
D2 a, ADR-0088, ADR-0034 A2, the one-boot rule, his instruction). Four choices the review left open were made by the
coordinating session under his instruction "ok avvia automaticamente e non chiedermi conferma" and are recorded in
ADR-0089 as the session's, ratified with it (ADR-0089 status, docs/adr_0089_draft.md:21-27): B-1's 4 GiB, C-3's
evidence rule, C-1's stop-and-disable and readback, B-2/N-7's single name.

Paths: A = docs/adr_0089_draft.md, S = specs/usb_probe.md, P = docs/gate1/sitting_plan.md, R = docs/gate1/ratifica.md,
RD = R0567_USB_Board_Probe.md (all under releases/R0567_USB_Board_Probe/). Line numbers at this commit (after main
09a66ad7, R0566 FROZEN, was merged into r0567-gate0; ADR-0088 and ADR-0034 A2 are now cited on main).


B-1 (inbound window citation) - APPLIED, 4 GiB adopted (the session's choice)
  - The citations re-read at the pins before writing: DT dma-ranges PCIe 0 -> CPU 0, 0xC0000000
    (bcm2711.dtsi:584-585, the wrapper comment :580-582); Linux memc_size from the range when "brcm,scb-sizes" is
    absent (:895-903), the sum rounded to a power of two (:905-910), cpu_addr 0 (:912-916), the overlap paragraph
    (:933-938), SCB0 = ilog2 - 15 (:1106-1110); U-Boot RC_BAR2 at :494-556, rounded by brcm_ibar_round_size (:546),
    SCB0 from the same rounded size (:653-664: "1GB -> 15" is the formula's example); Circle MEM_PCIE_DMA_RANGE_SIZE
    0x100000000 in the RASPPI == 4 branch (include/circle/memorymap64.h:100-103). The reviewer's reading is right:
    every witness programs 4 GiB on this DT, and revision 1's U-Boot citation did not carry 1 GiB.
  - A:272-285 (D5.3): 4 GiB, SCB0 17, RC_BAR2_LO 0x11, MISC_CTRL 0x88003480, the overlap quote; 1 GiB recorded as the
    rejected alternative. A:228-233 (D4.4): the window 4 GiB; the DMA block below the DT's 3 GB range (0xC000_0000).
    A:448 (H13) re-cited; A:474-476 (conventions). A:21-27 (status: the session's choice).
  - S:286-292 (S2: MISC_CTRL 0x88003480; RC_BAR2_LO 0x00000011 with :305-317 and :895-916); S:112-120 (section 3:
    PCIE_RPI4_IN_SIZE, PCIE_RPI4_DMA_LIMIT); S:157-160 (section 4's DMA check); S:728 (T-ENC: 0x88003480, 0x11);
    S:774 (K25: the 1 GiB mutant).
  - Not split into H13a/H13b: with the lineage's value adopted, H13 is one hypothesis again.

B-2 (check_flip_mbox.sh M3, and the second caller) - APPLIED
  - The firmware revision is read through am_fb_rpi4_probe_property (tag 0x00000001), so usbp_prop is the probe's
    only mailbox caller and the host fake sees every message: A:323-330 (D6.3), S:197-211 (5.2), S:269-272 (S0),
    S:471-472 (L1's tokens).
  - Amends row 1 (A:515) and D6.7 (A:348-357): M1 ten; M2 gains usbp_prop; M3's BOOT gains usbp_prop, with the reason
    (views F/M/CAL resolve only AM_CORES* and AMINDS_VSYNC_ALIGN, check_flip_mbox.sh:46-51, :165-178); M9 as drafted.
  - S:673-694 (10.3): M1 (:48-49) at S:674, M2 at S:676, M3 (BOOT at :51; header :17-21 annotated) at S:680, M9 (b)
    tightened at S:692 to keep BOOT's new member init-only; the self-test mutant K9d (a run-phase ks_on_status
    calling usbp_prop, killed by M9 (b)), and K9e (the old direct call returning, killed by M2 and T-STRUCT (g)):
    S:757-758; T-STRUCT (g) at S:735.

C-1 (a FAIL after bus-master enable leaves a running controller) - APPLIED (the session's choice for the form)
  - DISABLE defined once, S:240-244 (6.2): R/S = 0, HCH = 1 within 100 ms if the operational base is known, then the
    VL805's Command = 0 through configuration space, printed LD (S:560-563). Run after every FAIL from S8's Command
    write on (S:364, the FAIL definition S:238-239) and at the end of S13 whatever the result (S:447-448).
    ADR text: A:400-408 (D8.4) with the reason (the window covers all of RAM; a zeroed DCBAA[0] would be fetched).
  - The readback before DCBAAP: S:406-409 (S11 READBACK), L17r (S:540-543), FAIL S11 "mem readback"; A:214-218 (D4.3).
  - The ADF copy: P:30-33 (CONSIGLIATO); R item 7.
  - Tests: T-SEQ's readback and end-of-scenario R/S/Command checks (S:730); K22, K23 (S:771-772).

C-2 (post-notify attribution and link drop) - APPLIED
  - (a) RC POST after each notify, before any outbound access: S:346-349, line L9b (S:507-511); a difference is a
    printed finding, not repaired, not a FAIL. A:340-341 (D6.4).
  - (b) LINK WATCH: STATUS every 10 us through the 1 ms, then up to 100 ms more if down; link=up|bounced|down with
    t_down_us/t_up_us on L9 (S:342-345, S:502-506); conventions A:467-468.
  - Tests: T-SEQ scenarios (link bouncing; BASE_LIMIT changed by the handler), S:730; K24 (S:773).

C-3 (form B reachable only if MMIO reads on a silent controller complete) - APPLIED: form B decided from
     configuration-space evidence before the first outbound read (the session's choice: the option that cannot hang
     the boot at that read)
  - The rule, A:304-322 (D6.2) and S:338-356 (S7): evidence := w50 changed by the notify, or w50 >= 0x0138C0 and not
    all-ones (rpi-6.12.y xhci-pci.c:30, :257-265, :471-472; H9, now marked as steering control flow, A:444). After A:
    unrecognised or no evidence -> B. After the last form: no evidence -> FAIL S7 "no firmware evidence", the
    controller's memory never read. S8's silent-controller retry of revision 1 removed (S:370-373).
  - Recorded, as asked: (1) B may be sent when A sufficed; (2) what the sources say of an extra notify: NOTHING about
    its effect - Linux's comment (reset-raspberrypi.c:35-41) speaks of one load after a PCI reset; U-Boot sends it at
    most once per boot through a done flag and gives no reason (msg.c:220-223); Circle sends it once
    (xhcidevice.cpp:146-150); a VideoCore that never replies to B leaves the log at the "S7 notify B" marker (A:313-319).
  - Config space may give no usable evidence (H9 is a hypothesis): the accepted risk and its cost are declared in the
    sitting plan (P:69-76) and as register row R-USBP-FWEVID (A:533; RD Register). The reader's "B sent, need not
    shown" (S:512-516).
  - Tests: the fake fails any read of XB before evidence (S:730); K5b (S:750).

C-4 (one definition per address) - APPLIED
  - pcie_rpi4.h holds every number of the path once (S:112-119; A:134-138); mmu.c's USBP_RC_BLOCK_PA and
    USBP_WIN_BLOCK_PA are derived by rounding down, XB is PCIE_RPI4_OUT_CPU, the window and bridge values come from
    the encoders (S:120-134, S:233-234), with _Static_asserts (S:125-129). T-STRUCT (f) extended to every literal of
    the path (S:735); T-ENC checks the derived values (S:728).

C-5 (L13 against S10's tolerance) - APPLIED
  - L13 INFO (S:524-526); the HCH/HSE/HCE verdicts moved to L16 (after the reset, CNR too, S:535-537) and L18 (after
    Run, S:544-545); the reader's PASS rule names L16, L17r, L18 (S:606-609).

C-6 (the sitting's outcomes) - APPLIED
  - The INVALID class with exit code 3, repeated once: no L0; not exactly one banner; no " usb-probe=on"; a log ending
    on a marker while he reports the desktop; a capture cut short (S:579-582, S:600-605). The reader takes his report
    as arguments.
  - L0 isr_a = 1: the SError criterion UNREADABLE for the boot (S:467-470; the RESULT's isr_base S:449-454 and
    S:564-566; the reader S:606-609).
  - The partial combinations tabulated, Italian, with "non si ripete niente" stated for every VALID boot (P:38-68).

N-1 HARD_DEBUG CLKREQ: reworded "not written, printed" (A:266-269; S:280-282).
N-2 SSC_CNTL write masked to 16 bits, citing the u16 wrdata (Linux :347-348): S:314-315; T-ENC case (S:728).
N-3 usleep_range at :390, not :384: S:316.
N-4 the BAR-at-notify variant recorded (Linux's PCI core places BARs before the driver's notify; the probe follows
    Circle, xhcidevice.cpp:146-152): A:336-339.
N-5 a mutant cleaning after the doorbell (the fake samples at the doorbell), K21 (S:770); the fake's rules for HCRST
    while HCH = 0 (xHCI p.360, E18) and ERSTBA while HCH = 0 (p.394, quoted): S:730.
N-6 T-MMU's harness includes pcie_rpi4.h (and mmu.h): S:731.
N-7 one name for the binding, usbp_prop, declared in usb_probe_hw.h, defined on the board in usb_probe.c and on the
    host in fake_xhc.c; usbp_hw_prop no longer exists: S:61-64, S:189-191; A:129-133.
N-8 check_board_hash.sh scans am_fb_rpi4.c too: listed in 10.5 with why its rules hold (S:703-705).
N-9 H17 INFO or NOT-REACHED only (A:452; S:593-595); G1 an explicit state machine (S:583-591).
N-10 the five judgments recorded as sound (S:821-823).

Also changed for consistency: the worst-case duration (S:455-456, 4.9 s); AT-7 and AT-9 (S:791-799; RD Acceptance);
the sitting plan's line meanings for notify, rc post, mem readback, disable and isr_base (P); his sheet (R: items 7-10,
"DA DECIDERE: niente" kept, since every new choice is the session's under his instruction and stated as changeable);
the Release Document's status, scope and register (RD); both revision logs (A:545-556, S:828-838).
With R0566 merged (09a66ad7, the coordinator's message of the same rework): the citations of ADR-0034 A2.4 and
ADR-0088 S3 moved from branch r0566-gate0 to main (A:34, A:511, A:517-518); the spec's base paragraph; spec 10.5b
(check_cck_structure.sh's base is now R0565's sat c3 image 8d83b210, BASE_COMMIT 836a7801: R0567's shipped image must
read SAME STRUCTURE, which follows from AT-2; S:708-714, AT-2 S:781-782); the Release Document's NEXT; and the
R0567 row in NATIVE_USB_INPUT_MILESTONE_STATE.md, deliverable 6 of Gate 1, written now that R0566 is on main.

Not applied, nothing: every finding is applied. Nothing in the review required changing a rule of his.
Next: a narrow blind re-review on Opus against blind_review_1.md and this file.
