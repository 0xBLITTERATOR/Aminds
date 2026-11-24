R0568 - GATE 3, STEP 1: THE IMPACT OF ADR-0089 AMENDMENT A1 AND OF SITTINGS S1 / S1b ON R0568's RATIFIED TEXTS
==============================================================================================================

Date: 2026-11-24. Gate 3 (Opus 5.5, claude-opus-5-5, the gate-new-mechanism-implementation subagent, as R0568's Gate 0
model decision orders; .claude/settings.json carries no model key; ~/.claude/settings.json sets effortLevel "high").
Branch r0568-gate0, worktree /home/francesco/aminds-build/r0568-gate0-wt.

OUTCOME: THREE ITEMS ARE CLASS (ii), changes to ratified rules or design of ADR-0090 / the spec / his sheet. GATE 3 STOPS
HERE, as the coordinator's brief orders: no test, no code, no image, no verify has been written or run. The (ii) items go
to Francesco; the (i) items are listed and, where they touch an unratified working text, applied.

Texts read for this record
- R0568 (ratified 2026-11-23, "a: ratifico (Recommended)", texts at 48c9159a): R0568_USB_Enumeration.md;
  docs/adr_0090_draft.md (revision 4); docs/adr_0088_a1_draft.md; specs/usb_host.md (revision 4); docs/gate1/
  sitting_plan.md; docs/gate1/ratifica.md; docs/gate2/* (attempts 1-3, responses 1-3, mechanical_check_3.md).
- R0567 as merged (main 405589f7): docs/adr/0089-native-usb-board-probe.md, AMENDMENT A1 (:681-1121); specs/usb_probe.md
  revision 5; docs/gate4/s1_record.txt, s1b_record.txt, s1b_reader_output.txt; src/hal/rpi4/pcie_rpi4.{c,h};
  docs/gate3_a1_record.txt, gate4_record.md, gate5_freeze.md (finding F-1).
- The S1b capture, read in place (logs/r0567_s1b_usbprobe.log in /home/francesco/projects/Aminds, root-owned, read only).
  NOTE: the file is now 60,881 bytes (sha256 992e6d09...), not the 59,748 bytes / 8f1f3473... of s1b_record.txt. Its
  first 59,748 bytes hash to 8f1f34736ad95932..., the recorded value: the capture GREW after the record (Kickstart status
  lines appended; one banner). The recorded content is intact; nothing below rests on the appended tail.
- xHCI 1.2c (Intel 868295, ADR-0088 S1), text layer /home/francesco/aminds-build/ref-notes-usb/spectxt/868295.txt:
  Table 7-8/7-9 (PSIC, p.481), Table 7-10 and its notes (p.482-483), §7.2.2.1.2 and footnote 120 (p.485-486), Table 6-4
  Speed (p.408), §4.24.2.1 Integrated Hubs (p.328-329), p.304-305 (Speed behind a hub, SSP only).


1. THE MERGE (STEP 1.1)
-----------------------

Merge commit 13b013fe: main 405589f7 (R0569 FROZEN, R0567 FROZEN with ADR-0089 A1) into r0568-gate0 (5acc424a). Files
changed on both sides since the merge base 09a66ad7: one, NATIVE_USB_INPUT_MILESTONE_STATE.md. One conflict, the release
ledger (adjacent rows): the P1 and P2 rows taken from main (R0566's and R0567's freezes), the P3 row from this branch
(R0568's Gates 0-2; main read "not opened"). Both sides' meaning kept. No R0568 file was touched by main; every other
file merged without conflict.

R0567's code at the merged base is the code S1b sat: git diff 1b35b5ad..13b013fe of pcie_rpi4.{c,h}, usb_probe.{c,h},
usb_probe_hw.h, mmu.c, am_fb_rpi4.c and main.c is EMPTY.


2. WHAT S1 AND S1b ESTABLISHED THAT R0568 USES [OBS, two boots of the probe; read_s1.py's output unless named]
--------------------------------------------------------------------------------------------------------

- S1b: S1 VERDICT PASS, RESULT PASS isr_a=0, every isr_a 0 (image fb4d227e... from 1b35b5ad).
- D-6, seen at S1 (C2 L9) AND AGAIN AT S1b (E2): the notify's handler sets the VL805's Command register to 0x00100146
  (Memory Space, Bus Master, bits 6 and 8). ADR-0089 A1 Context 3 (:739-750): "This REFUTES the premise of ratified
  D8.4, 'Before S8 the device cannot master the bus'".
- S1b CMD0: the pre-sizing Command write (A1.11 (a.2)) read back 0x00100000, bits 1-2 = 00; L7/L11 cmd 0x00100006
  after S8's write.
- H11: slots=32, spb=31, PAGESIZE 0x00000001, csz=0, ports=5 (hcs1 0x05000420, hcs2 0xfc000031, hcc1 0x002841eb: PPC 1).
- H12 / L14: capability n=2 (off 0xb0) d2=0x10060101: USB 2, port 1, count 1, HSO 1, IHI 1, PSIC = 1, slot type 0;
  n=3 (off 0xd0) d2=0x10000402: USB 3, ports 2-5, PSIC = 1. The probe prints d0-d3 only: THE PSI DWORDS (offset 10h on,
  xHCI Table 7-10) WERE NOT READ at S1 or S1b. read_s1.py parses psic and has no row for it.
- H15 under A1.6's corrected rule: port 1 after HCRST and Run 0x400202e1 (CCS 1, PED 0, PR 0, PLS 7, PP 1, CSC 1, WDE 1),
  one type-34 event for port 1; before HCRST (L15) 0x40200e03 (CCS 1, PED 1, U0, speed field 3, PRC 1).
- H9a/H9b: w50 0x00000000 before the notify, 0x000138c0 after: >= 0x0138C0, so ADR-0090 D7.6's TT quirk is not selected
  on this board's firmware.
- L13 before S10: usbcmd 0, usbsts 0x00000001 (HCH 1); cnr_us 1; H10 HCIVERSION 0x0100; H13, H14 No Op and Enable Slot
  code 1.
- ADR-0089's new H18 (SW_INIT_1 = 0x00000003 at an SD-card handover) CONFIRMED.


3. THE IMPACT LIST
------------------

Class (ii): a change to a ratified rule or design. STOP; Francesco's.
Class (i): mechanical (an anchor, a base, a name); applied or recorded for placement.

--- (ii) ---------------------------------------------------------------------------------------------------------------

X-1 (ii)  CORE 0's DISABLE AFTER A start = 2: THE LATCH IS "B7's COMMAND WRITE", ON A PREMISE S1 AND S1b REFUTED.
  Ratified R0568 text:
    - ADR-0090 D13.7 (b) (adr_0090_draft.md:771): "on start = 2 after B7's Command write"; D13.7's lead (:766-768) cites
      ADR-0089 D8.4 as requiring the configuration half "ALWAYS once S8 has written it";
    - spec 6.1 B9 (usb_host.md:364-367): "if B7's Command write was made, the configuration half of ADR-0089 D8.4";
    - spec 6.12 (usb_host.md:588-590, :601): "(b) start = 2 after B7's Command write"; "With start = 2 before B7's
      Command write there is nothing to disable and the flag is never set.";
    - spec 11.1 CORE 0's DISABLE (usb_host.md:898-903): the scenario "start 2 BEFORE B7 (nothing written ...)";
    - spec 12 K48 (usb_host.md:1048) as worded on that scenario;
    - ADR-0090 Amends row 9a (:1034): "carried to the USB-host image ... the configuration half on core 0 on DEAD,
      start 2 ...";
    - his sheet, docs/gate1/ratifica.md:64-65: "(solo se il core 3 e' davvero partito: se il controller non e' mai stato
      acceso non c'e' niente da spegnere)".
  What changed: D-6 [OBS, S1 C2 L9 and S1b E2]: after the notify (R0568's B6) the VL805 already has Memory Space and Bus
    Master set, before R0568 writes anything to its Command register. ADR-0089 A1.11 (a.1), his D-B1 "a: spegni sempre
    (Recommended)", replaced ratified D8.4's scope by "on every FAIL after the first notify was sent" (:991-1000; the
    "notify sent" flag set immediately before the first mailbox call of tag 0x00030058, :987-989).
  Consequence under R0568 as ratified: a FAIL at B6 ("no firmware evidence") or at B7 before the Command write (BAR0
    above 64 MB, a wrong BAR type) sets start = 2 WITHOUT the disable, and leaves the VL805 bus-master enabled behind
    the 4 GiB inbound window for the whole boot - the risk A1.11 (a) was ratified to remove.
  Why not (i): it moves the trigger of a ratified safety rule, rewrites a ratified host-test scenario and a mutant, and
    contradicts the reason in his sheet. ADR-0090 D15.4's own split puts it with him: "a text change goes back to him
    with the reason".
  The session's proposal (for him to ratify, not applied): carry A1.11 (a.1) into R0568 - core 0's latch set
    immediately before the first usb0_prop call of tag 0x00030058 (after the "> B6" marker); on start = 2 with the
    latch set, the configuration half (Command = 0 through configuration space, the link checked first, pending while
    it is down) exactly as D13.7 already words it for (b); with start = 2 before the notify (B1-B5 FAILs, the new B1
    "bridge reset" included) nothing is written. T-BOOT's scenario becomes "start 2 after the notify and before B7 ->
    disabled" plus "start 2 before the notify -> nothing"; K48 reworded on the new boundary; the "why=start2" token kept.

X-2 (ii)  B7 SIZES BAR0 WITH THE VL805's MEMORY DECODE AND BUS MASTER ON.
  Ratified R0568 text: ADR-0090 D3.1 (:243-244) "BAR0 placed ... the VL805's Command register memory space and bus
    master on - P2 SPEC 6's S0-S8 configuration half"; spec 6.1 B7, B7a (usb_host.md:359-362); spec 7.1's boot line
    "[USBH] boot bar0 pcie= size= cmd=" (:614), which read_s2.py's G1 holds.
  What changed: ADR-0089 A1.11 (a.2) (:1001-1012): S8 writes Command 0 (link checked, read back, the token cmd0= on L11)
    BEFORE sizing BAR0/BAR1, because the notify left decode on (D-6); S1b read cmd0 back 0x00100000. R0568's own B7
    names no such write, and usb_probe.c, where the probe does it, is not built in a USB-host image (ADR-0090 D1.2).
  Why not (i): D3.1 points at "P2 SPEC 6's S0-S8 configuration half", which now contains (a.2), but its own step list
    and the spec's B7 and boot-line grammar (fixed before the sitting, SPEC 7) do not; adding a configuration write, its
    readback and a log token to B7 is a change of the ratified sequence and of the S2 log grammar.
  The session's proposal: carry A1.11 (a.2): B7 begins with Command = 0 (link checked, read back), printed as
    cmd0=<w/r> on the bar0 line, not a FAIL; then sizing and placing as ratified; B7a unchanged. The fake models the
    handler's 0x146 after a recognised notify and records "BAR sized with memory decode on" (R0567's A1.9 rule); one
    mutant (the pre-sizing write skipped). Bundled with X-1 by cause (D-6); he can separate them.

X-3 (ii)  PSIC = 1 ON THE USB 2 PROTOCOL: R-USB-PSIC FIRES, AND R0568's RATIFIED REMEDY CANNOT BE EXECUTED.
  Ratified R0568 text:
    - spec 6.2 W5 (usb_host.md:385-387): "the USB 2 one required [usb2]; PSIC != 0 for USB 2 [psic]" - a DEAD reason
      (6.12, :582-583);
    - ADR-0090 D10.4 (:631-634): Speed IDs "1 FS, 2 LS, 3 HS when the USB 2 protocol's PSIC = 0 (Table 7-13, p.485)
      [P2:H12: if S1 shows PSIC != 0 for the USB 2 protocol, Gate 3 maps the speeds from S1's PSI values before the S2
      image is built, D15.4]";
    - the P2 table, H12 (:934): "BY PART: a USB 2 protocol present and PSIC = 0 used ... a PSIC != 0 adds S1's PSI
      mapping (D10.4)";
    - Register R-USB-PSIC (:1052): owner R0568 Gate 3, trigger S1's L14;
    - spec 11.1's fake "PSIC 0" (:849) and N23's "PSIC 2" -> DEAD (:968).
  What S1b shows: PSIC = 1 for the USB 2 capability (and for the USB 3 one) [OBS, L14 d2=0x10060101]. By D15.4's
    counting rule (an INFO value "REFUTED for P3 if it does not" meet the part's condition) the part "[P2:H12].PSIC = 0"
    is REFUTED, although read_s1.py prints H12 CONFIRMED (P2's own H12 claims no PSIC value).
  Consequence under R0568 as ratified: W5 makes the controller DEAD "psic" at start ON THIS BOARD: C1 FAILs, nothing is
    enumerated, S2 would read nothing of P3.
  Why the ratified remedy cannot run: D10.4 says Gate 3 maps the speeds "from S1's PSI values"; there are none. The
    PSI dwords (offset 10h onwards, xHCI Table 7-10, p.482) were never read (section 2).
  What the primary source says [PRIMARY, xHCI 1.2c, read at the text layer]:
    - p.481 (Table 7-8, PSIC 31:28): "If this field is non-zero, then all speeds supported by the protocol shall be
      defined using PSI Dwords, that is, no implied Speed ID mappings apply."; footnote 120 (p.485): "The Default Speed
      ID Values shall be presented in PORTSC Port Speed field only if no PSI Dwords are defined (PSIC = '0')";
    - p.482-483, the note under Table 7-10: "An xHC implementation that employs an Integrated Hub to provide USB Full-
      speed and Low-speed support and only provided a USB 2.0 High-speed BI may define a USB2 xHCI Supported Protocol
      Capability data structure with a single PSI Dword (PSIC = 1), where the PSI Dword at offset 0Ch would define PSIV
      = 3, PLT = 0, PFD = 0, PSIE = 2, and PSIM = 480." - the VL805's form exactly (IHI 1, count 1, PSIC 1), and
      consistent with L15's speed field 3 for the internal hub before HCRST [OBS]; the PSI dword's own value is NOT
      observed;
    - Table 6-4 (p.408), Slot Context Speed: "Refer to the PORTSC Port Speed field in Table 5-27 for the definition of
      the valid values."; §4.5.2 (p.84) "Defined by downstream facing port attached to the device".
  WHAT NO TEXT READ STATES (No Fabricated Knowledge, Manifest §6.4): the Slot Context Speed value for a LOW- or
    FULL-speed device behind the integrated hub when the USB 2 capability defines only PSIV 3 (the keyboard and the
    mouse are LS, the Competition Pro FS: all three of S2's devices). p.304-305 address Speed behind a hub for SSP only.
    The session does not pick a plausible value.
  Options, for him (none applied):
    (a) [recommended, after an investigation] amend W5 and D10.4: W5 reads the USB 2 capability's PSIC PSI dwords (at
        most a bound, e.g. 15, the field's width), logs them (the up record or a new psi record, fixed before the
        sitting), and requires the root port's PSIV to be defined by a symmetric PSI of 480 Mb/s (else DEAD "psic"); the
        LS/FS Speed values behind the integrated hub set by a source found first - a gate-deep-investigation of xHCI
        1.2c (§4.3.3, §4.5.2, §4.24, §6.2.2, §7.2, the errata) and, as [HYP] only, the lineage's handling at its pin
        (ADR-0088 S2) - or, failing a source, a declared [CONV] read at S2 as a new hypothesis;
    (b) drop W5's psic DEAD and use Table 7-13's default IDs as a [CONV] - against p.481's "no implied Speed ID mappings
        apply", so not recommended without (a)'s investigation;
    (c) a probe boot to read the PSI dwords before P3 is built - one more sitting, against "dobbiamo ridurre al minimo
        e all'essenziale i run sulla board"; not recommended (S2 can log them under (a)).

--- (i) ----------------------------------------------------------------------------------------------------------------

I-1  B1-B4 follow P2's S0-S5 at REVISION 5, not revision 4. ADR-0090's citation form pins "P2 SPEC <n>" to revision 4
     (adr_0090_draft.md:104-105); spec 6.1 B1-B4 (usb_host.md:348-352) says "exactly as P2 SPEC 6 S0-S5 performs it ...
     through pcie_rpi4's own functions ... Gate 3 calls pcie_rpi4's interface as R0567 merged it". A1.2's rule (no
     root-complex offset other than SW_INIT_1 while bit 1 may be set, :818-830) binds P3 by its own register row
     (R-USBP-RCRESET: "P3's driver inherits the rule"); A1.3's release guard is already inside pcie_rpi4_reset
     (pcie_rpi4.c, o->released). So B1 = S0's single SW_INIT_1 read, S1 with its guard (a stuck bit 1 -> FAIL B1
     "bridge reset", start = 2, no disable: no notify sent), S1r's seven reads after the release (INFO), S2-S5 with
     H7's Command-half comparison (A1.5). Inside B9's "any FAIL in B1-B7a". Recorded as the shift; applied when the code
     is written.
I-2  The boot rc line's keys (spec 7.1, usb_host.md:610: "the names and values P2 SPEC 7's L2-L7 print, same keys") are
     revision 5's: L2 swinit= only; L3 swinit= hdbg=<0x|none> ok=; L3r rev= status= hdbg= miscctl= id= class= hdr=
     t_us=; L4-L7 as before (L7's comparison the Command half). Fixed in read_s2.py's G1 before the image.
I-3  H7 (A1.5): rests on RESULT PASS (D15.4); the mask is pcie_rpi4's. Nothing of R0568 changes.
I-4  H15 corrected by A1.6 to "CCS 1, PED 0, PR 0, PLS 7, PP 1 after Run, no port reset; speed not judged". R0568's design
     already resets the port before it reads the speed (W12 queues CCS = 1; E2: PR = 1, the PRC event, PED must read 1,
     speed = PORTSC 13:10), as A1.6 says ("High speed is read only after a port reset, which is P3's"). ADR-0090's
     wording of H15 (P2 table :936 "at high speed after Run"; D9.1 :559 "[P2:H15; H18]: on the first USB 2 root port,
     high speed") becomes a dated note at placement; the fake's port 1 after Run modelled as S1b's 0x400202E1 (one type-34
     event) in T-ENUM's nominal script.
I-5  "S1's PORTSC after Run (PP, HCCPARAMS1.PPC)" (P2 table :938): PPC = 1, PP = 1 on port 1 -> W12's PP write is not
     taken on this board; both branches stay host-tested (N7).
I-6  The stacked case does not arise. S1 FAILED, the corrective was R0567 itself returned to Gate 1 (A1), its S1b sat and
     PASSED, and R0567 froze and merged before P3 is built: ADR-0090 D15.4's case "FAILED and a corrective release sat
     before P3 is built". So D15.3's two-boot visit and D15.5's tolerance rule do not apply; S2 is one boot of its own;
     read_s2.py --s1 on the S1b capture prints V INFO "unstacked". The sitting plan's stacked section
     (sitting_plan.md:111-135) is moot; spec 14.0's stacked branch likewise.
I-7  A name collision: ADR-0089 A1 added H18 (SW_INIT_1 at handover) beside ADR-0090's own H18 (the internal hub).
     ADR-0090 already writes P2's as [P2:Hn]; read_s2.py's V reads read_s1.py's H1-H16 rows only (spec 8 V), so the
     readers do not collide. Recorded; a dated note at ADR-0090's placement.
I-8  The shipped image is kernel8-r0569-shipped.img (sha256 daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a),
     not kernel8-r0565-shipped.img (ADR-0090 D16.1 :885: a dated note at placement). build_identity_r0568.sh's F is the
     newest build_shipped_r*.sh at B, build_shipped_r0569.sh (name r0569-f); F must also cmp-equal the delivered
     kernel8-r0569-shipped.img.
I-9  The sitting plan's rollback (sitting_plan.md:51, "oggi kernel8-r0565-shipped") is kernel8-r0569-shipped. APPLIED in
     this commit, with a dated note.
I-10 check_cck_structure.sh's pin at the merged base is unmoved: BASE_COMMIT 836a7801, BASE_IMG 8d83b210, BASE_ELF
     cf3d89b7, BASE_NAME r0565-f (releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh:88-91);
     neither R0569's freeze nor R0567's moved it. AT-3's numbers stand.
I-11 [P2:H11] by part stands: MaxSlots 32 >= 8, spb 31 <= 128, PAGESIZE 4 KiB, CSZ 0 (both sizes stay handled).
I-12 [P2:H9a] "w50-is-version" stands (H9a CONFIRMED, 0x000138c0): ADR-0090 D7.6's TT quirk is not selected on this board;
     H27's S2 check reads its "not needed" side; N8 still proves the quirk on the host.
I-13 [P2:H13] the DMA window: S1b's probe block at 0x00b50000 < 0xC000_0000; U's usbh_dma address is checked at W0 and
     printed (up2 dma=), as ratified.
I-14 R-USBP-RCRESET (owner P3, trigger "P3's Gate 0, or a source found later"): R0568's Gate 0 preceded A1, so the row's
     trigger is met here instead. No source on the BCM2711's behaviour in reset has been found; the rule is inherited
     (I-1); the row stays OPEN, its owner noted as R0568 -> the next USB release that touches the root complex.
I-15 The image folder: spec 14.7 (usb_host.md:1107) names /home/francesco/aminds-target-images/kernel8-r0568-s2-usbhost/;
     the coordinator's brief puts it in /home/francesco/aminds-build/r0568-images/<kernel-folder>/ (he delivers). A
     recorded deviation by instruction, when the image is built.
I-16 Line anchors at 09a66ad7 (spec §1, §3, §10) are re-read at the merged base before editing (spec 14.1); not done yet.

Outside A1, carried (not an A1 item, listed so it is not lost):
F-1  tests/check_den_worker.sh W9-4 fails on the SHIPPED F ELF itself (R0567 gate3_a1_record.txt:168, :228; gate5_freeze.md
     :68). R0568's AT-4 and spec 10.7 say the den scan passes UNCHANGED on U's ELF; it cannot, as worded. R0567 read the
     same row as "the probe adds no rejection" (equal results on U and the shipped ELF). The session would read R0568's
     AT-4 the same way and record it; flagged for him because AT-4 is ratified wording.


4. AT-12: EVERY [P2:Hn] OF ADR-0090 AGAINST S1b's READING (D15.4; the record AT-12 asks for before the S2 image)
--------------------------------------------------------------------------------------------------------------

| [P2:Hn] | R0568 rests on | S1b | for R0568 |
| H1-H5, H7, H13 | D3.1 core 0's path (RESULT PASS, P2's code unchanged) | RESULT PASS; code merged = 1b35b5ad | stands, at revision 5 (I-1) |
| H6 | B5's identity | 0x34831106 | stands |
| H8, H9a, H9b | B6's notify rule | A suffices; w50 0 -> 0x138c0 | stands; TT quirk not selected (I-12) |
| H10 | 1.0 only | 0x0100 | stands |
| H11 by part | MaxSlotsEn 8, spb, 4 KiB pages | 32, 31, 4 KiB, CSZ 0 | stands (I-11) |
| H12 by part | USB 2 protocol present | port 1, IHI 1, slot type 0 | stands |
| H12 by part | PSIC = 0 (speed IDs, W5) | PSIC = 1, PSI dwords unread | REFUTED for P3 -> X-3 (ii) |
| H14 | D6.2's maintenance (rings) | No Op, Enable Slot code 1 | stands; H26 still S2's |
| H15 | the first enumeration | corrected by A1.6, CONFIRMED | stands (I-4) |
| H16 | nothing | - | - |
| H17 | nothing (printed only) | INFO | - |
| PORTSC after Run | W12's PP branch | PPC 1, PP 1 | stands (I-5) |
| (premise, not an H) | "before B7 the VL805 is off the bus" (D13.7 (b)) | refuted: 0x00100146 after the notify | -> X-1, X-2 (ii) |


5. WHAT THIS COMMIT CHANGES
---------------------------

- This record.
- docs/gate1/sitting_plan.md: the rollback name (I-9), with a dated note.
- R0568_USB_Enumeration.md: the status line and Gate 3's row (Gate 3 stopped at step 1).
- NATIVE_USB_INPUT_MILESTONE_STATE.md: P3's cell (Gate 3 stopped at step 1; three items with him).
Nothing in ADR-0090's draft, ADR-0088 A1's draft, the spec or his sheet is edited: they are ratified texts, and the (ii)
items are his; the (i) items that touch them are placement notes (I-4, I-7, I-8) or shifts recorded here (I-1, I-2).


6. WHAT RESUMES GATE 3
----------------------

His decision on X-1 and X-2 (recommended: carry A1.11 (a.1) and (a.2) into R0568, as he chose them for the probe), and
on X-3 (recommended: option (a), preceded by a primary-source investigation of the LS/FS Speed value under PSIC = 1);
the amended texts put through whatever review he orders for an amendment of a ratified ADR (ADR-0089 A1 had a blind
Gate 2); then Gate 3 STEP 2 from its start, on this merged base (13b013fe or later).
