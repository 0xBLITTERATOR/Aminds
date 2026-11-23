R0567 - GATE 2 ATTEMPT 2: THE RESPONSE (revision 3 of ADR-0089 and of the spec)
================================================================================

Date 2026-11-23. Model in force: Opus 5.5 (the release's rule-14 deviation; the reviewer was Opus, as decided).
Input: docs/gate2/blind_review_2.md (targeted; BLOCKED on B-3, B-4; C-7..C-15; N-1..N-8; the two §10.5b
refinements), read in full. Every finding is applied. No rule of his changes. The session's choices under his
instruction "ok avvia automaticamente e non chiedermi conferma" stand; where a fix narrows one, the narrowing is
recorded beside the choice in ADR-0089's status (B-3 narrows choice (iii), DISABLE's guard; B-4 and C-8 narrow choice
(ii), the evidence rule). No safety logic was weakened to let a test pass: the fake's rules (CNR, HCRST, ERSTBA, the
XB-before-evidence read, bus-1 without link, and now the unaligned XB access) are unchanged or stricter, and the
probe's DISABLE and S8 were brought inside them.

Paths: A = docs/adr_0089_draft.md, S = specs/usb_probe.md, P = docs/gate1/sitting_plan.md, R = docs/gate1/ratifica.md,
RD = R0567_USB_Board_Probe.md, ST = NATIVE_USB_INPUT_MILESTONE_STATE.md (repository root); all others under
releases/R0567_USB_Board_Probe/. Line numbers at this commit, read back by script after the last edit.


B-3 (DISABLE writes where xHCI forbids) - APPLIED
  - DISABLE is now two guarded halves, S:241-253 (6.2). The MMIO half (R/S = 0, then HCH) runs only if the link is up,
    caplen passed S8's validity test, CNR = 0 was observed, and USBCMD reads neither 0xFFFFFFFF nor with HCRST set;
    otherwise rs=skipped with its reason. An all-ones USBSTS is "unreadable", never HCH = 1. The configuration half
    (Command = 0, bus mastering off) runs whenever S8 has written the Command register (S:249): configuration writes
    are not Operational writes, so xHCI p.365 and p.360 (E18) do not bar them.
  - LD's forms rs=<0|skipped> why=... hch=<1|timeout|unreadable|skipped> and its PASS rule: S:593-600. S13: S:471-472.
  - ADR: D8.4 rewritten with both halves and the quotes, A:431-445; the narrowing recorded beside choice (iii) in the
    status, A:31-34.
  - Tests: T-SEQ's CNR-stuck, HCRST-stuck and all-ones-USBSTS scenarios (S:779); mutants K26 (the guard removed) and K28
    (all-ones counted as halted), S:824, S:826. Spec :371's rule (no write before CNR = 0) and the fake's rules now
    agree with DISABLE.

B-4 (H9's witness does not carry the rule) - APPLIED
  - H9 split: H9a [HYP] "0x50 is the VL805's firmware version word" (rpi-6.12.y xhci-pci.c:257-265, :30, :471-472;
    the rpi-eeprom notes, research F1.4) and H9b [INF/CONV, no source] "the word differs before and after the load, or
    reaches the threshold only once loaded", board-checked L8 against L9/L10: D6.2 text A:323-332; the register rows
    A:482-483; the narrowing beside choice (ii), A:27-30. Gate 0's "before it, UNKNOWN" (gate0_research.md:492-493) is
    cited at A:330 and on L8 (S:522-527).
  - D6.2's and the spec's overreach removed: A:346-348 ("narrower than the boot cannot hang"); S:360-364 (the evidence
    computed "(ADR-0089 D6.2: H9a and the convention H9b)"), S:371-374; S:348 (S6's w50 cited as H9a); the reader's
    H9a/H9b rows, S:631-634.

C-7 (T-STRUCT (f) cannot pass) - APPLIED: scoped. In mmu.c and am_fb_rpi4.c the path's literals are checked only
  inside their #ifdef AM_USB_PROBE blocks; am_fb_rpi4.c:102's 0xC0000000u (ARM_TO_VC_BUS, the VideoCore alias) is
  named as the reason: S:784.

C-8 (a pre-notify word at the threshold authorises the read without a proven load) - APPLIED
  - Consequence (4) of D6.2, A:341-348; R-USBP-FWEVID widened, A:573.
  - pre=<b> printed on L8 and L9: S:360-364 (S7's pre :=), S:522-527, S:528-537. The reader's flag E1, S:635-636.
  - T-SEQ scenario (w50 at the threshold before the notify, the controller alive), S:779.
  - The sitting plan's accepted costs gain item (3), P:78-89; the outcome table's pre=1 row, P:63-64; the line
    meaning, P:106.
  - Softened wording: R:43-52 (item 9: "non legge mai il controller SENZA un segno ... Ma non e' una garanzia piena");
    ST:73 (the R0567 row: "never read on NO evidence ... authorises the read without a proven load"); S:371-374.

C-9 (S8 polls XB+caplen+4 before validating caplen) - APPLIED
  - VALIDITY FIRST: caplen >= 0x20, caplen % 4 == 0, hciver not 0x0000/0xFFFF before any USBSTS read, S:385-390, citing
    DDI 0487 M.d B2.8.2 through R0535's extract (releases/R0535_Secondary_Release/docs/sources/
    ddi0487_md_b2_8_alignment_device.txt:5-11); the poll after it treats all-ones as not ready, S:391-392.
  - L11 cnr_us=notpolled, S:552-553; the conventions row, A:521.
  - T-SEQ case: XB + 0x00 reading 0xFFFFFFFF (the fake fails any unaligned XB access), S:779; K27, S:825.

C-10 (M9 scoped too widely) - APPLIED
  - Every clause scoped to src/hal/rpi4/*.c and *.h (the set the check reads), S:726-735; the host tests named as
    outside it.
  - The chain closed, M9 (e): every usb_probe.c function other than usb_probe_run and usbp_prop is static, and usbp_prop
    is named in no .c of the set but usb_probe.c, S:732-735; K9d's kill by (e), S:738.

C-11 (outcome table gaps) - APPLIED
  - Row "RESULT PASS but a reader rule fails" (B1-B4, LD, L16, L18, L20, L21 -> VERDICT FAIL), P:51-55.
  - Row for a malformed capture (exit 2 -> INVALID), P:72-74; the reader prints "S1 VERDICT INVALID (malformed at line
    <n>)" before exiting 2, S:619-621.

C-12 (line orders contradicting G1) - APPLIED, one order everywhere
  - S7: L9 (or L10), then its L9b: S:358-368 (RC POST moved after the notify line), with the order stated at S:368;
    L9's text, S:528-537.
  - S11: L17, then L17r: S:430-434 (the old "L17" after the writes removed). G1 (S:622-625) already read this order.

C-13 (ADR and spec disagree) - APPLIED
  - Amends row 1 names the three tags 0x00030058, 0x00010002 and 0x00000001: A:555.
  - D8.3 carries the L0 baseline rule (UNREADABLE with isr_base=1; only with L0 = 0 does a later 1 fail): A:422-427.

C-14 (RD's AT-2) - APPLIED: RD:82-85, synced with S:833-834 (the SAME STRUCTURE clause, implied by AT-2's construction,
  the PASS line read by Gate 3).

C-15 (ratifica misnumbers the choices) - APPLIED: R:7-9 (the four revision-2 choices are items 8-11; item 3 named as
  Gate 0's D1); item 11 added for choice (iv), usbp_prop the single mailbox caller, R:57-59; R:11-16 (the attempt-2
  update, naming the two narrowed choices, 9 and 10); "DA DECIDERE: niente" kept with the items 3, 8, 9, 10, 11, R:61-62.

N-1 K9b and K9e: their call sites named (K9b a NEW function zz_probe_caller in main.c; K9e inside usb_probe_run), and
    what kills each: S:804, S:807.
N-2 T-MBOX gains (0x00000001, 0, 0): S:778.
N-3 CFG1 0x04 read after each notify (D8.4's "cannot master" premise): S:360-364; L9's cmd=, S:528-537.
N-4 L9 with link=down: id, cmd, w50, evidence read "none", no bus-1 access: S:358-359, S:528-537; P:110-112.
N-5 reset-raspberrypi.c :57-58 (re-read at the pin): A:367.
N-6 verify's COMMAND at CMakeLists.txt:5076 after R0566's merge (re-read): S:740-741.
N-7 L0 at the start of S0: the conventions row, A:520; D8.3, A:423.
N-8 S2's MISC_CTRL order: U-Boot's (:642-665) as the variant chosen, Linux's (:1085-1092, SCB0 at :1105-1116) recorded:
    A:292-295; S:298-301.

§10.5b refinements - APPLIED: SAME STRUCTURE worded as "implied by AT-2's construction" (the option off by default, so
  the F configuration --verify builds for itself is B's), and --verify is report-only (the script's :35, :220-221), so
  Gate 3 reads "check_cck_structure: PASS" itself: S:757-762; RD:82-85.

Also: both revision logs (A:588-594; S:883-889); the spec's and the ADR's status lines (S:4-7; A:4-8); the Release
Document's status and Gates table (RD:4-10); the state file's "Where it stands" (ST:14) and its R0567 row (ST:73).

Not applied: nothing. Next: a narrow blind delta check on B-3 and B-4 (the reviewer's recommendation), then his
ratification.
