R0567 - GATE 2 ATTEMPT 3: THE RESPONSE (revision 4 of ADR-0089 and of the spec)
================================================================================

Date 2026-11-23. Model in force: Opus 5.5 (the release's rule-14 deviation). Input: docs/gate2/blind_review_3.md (narrow
delta; B-3 and B-4 resolved; BLOCKED on the wording defect B-5; C-16..C-21; N-9..N-13), read in full. Every finding is
applied. NO DESIGN CHANGE: B-5 is a wording fix; C-16/C-17 tighten DISABLE's guard inside the design ratified in
revision 3; C-18 closes a hole in the evidence rule's arithmetic; C-19/C-20 correct claims; C-21 and the notes are
naming and test-list fixes. The spec, the fake's rules and the ADR agree: the fake still records an Operational write
with CNR = 1 or HCRST = 1, a USBSTS or USBCMD access with the link down, and an unaligned XB access as violations, and
the guard now makes none of them in any scenario. No rule of his changes. His sheet (docs/gate1/ratifica.md) is not
affected and is unchanged: its items 9 and 10 already state the evidence rule as "a sign, not a full guarantee" and
DISABLE's register half as "only when the controller's rules allow it and it answers".

The reviewer recommends no further blind attempt: a mechanical check of the lines below.

Paths: A = releases/R0567_USB_Board_Probe/docs/adr_0089_draft.md, S = .../specs/usb_probe.md,
P = .../docs/gate1/sitting_plan.md, RD = .../R0567_USB_Board_Probe.md, ST = NATIVE_USB_INPUT_MILESTONE_STATE.md.
Line numbers at the commit that adds this file (from git diff -U0 against 8cd238ea, then read back).


B-5 (DDI 0487 "makes" vs "may") - APPLIED in both places
  S:395-399   S8's VALIDITY FIRST: "which by DDI 0487 M.d B2.8.2 MAY be an Alignment fault: always if the location
              cannot support unaligned accesses, IMPLEMENTATION DEFINED otherwise (...:5-11); which case applies to the
              outbound window is not stated by any source read: a possible FATAL where a FAIL is designed".
  A:532       the conventions row "S8's validity test ...": the same wording, "(revision 4, Gate 2 B-5)".

C-16 (CNR clause on a past observation) - APPLIED
  S:244-251   DISABLE (1) clause (iii): "USBSTS, READ NOW, is not 0xFFFFFFFF (why=unreadable) and has CNR (bit 11) = 0
              (why=cnr) - a present reading, not S8's past observation, because S10's HCRST can re-assert CNR".
  S:605-607   LD: "cnr: CNR = 1 in USBSTS read now".
  A:441-445   D8.4's MMIO half: "USBSTS, READ NOW, is not 0xFFFFFFFF and has CNR = 0 (a present reading ...)".
  S:795       T-SEQ, the scenario "CNR re-asserted by HCRST and stuck, HCRST itself cleared (FAIL S10 "reset", LD
              rs=skipped why=cnr from the present USBSTS read, no USBCMD read or write; Gate 2 C-16)".

C-17 (the guard's evaluation order) - APPLIED
  S:244-251   "EVALUATED IN THIS ORDER; the first clause that fails names LD's why= and NO LATER ACCESS of the guard is
              made": (i) link, (ii) caplen (no access), (iii) USBSTS, (iv) USBCMD; "USBSTS is never read at an invalid
              caplen or with the link down, and USBCMD never with CNR = 1".
  S:605-607   LD: "why= names the FIRST failing clause of 6.2's order".
  A:441-445   D8.4: "evaluated in this order with no later access once one fails".
  S:795       T-SEQ, the scenario "the link lost after S8 (... LD rs=skipped why=link with NO USBSTS or USBCMD read,
              cmd=link-lost; Gate 2 C-17)".

C-18 (all-ones w50 after the notify counted as evidence) - APPLIED
  S:369-371   evidence := (id != 0xFFFFFFFF) && (w50 != 0xFFFFFFFF) && ((w50 != w50_0) || (w50 >= 0x000138C0)).
  A:323-326   D6.2's rule, the same, with the reason.
  S:793       T-ENC pinned: "(0, 0xFFFFFFFF) -> 0 (pinned: an all-ones word after the notify is never evidence, Gate 2
              C-18), and with id = 0xFFFFFFFF and w50 = 0x138C0 -> 0".
  S:795       T-SEQ, the scenario "XB valid but the notify A's id and w50 read 0xFFFFFFFF (evidence=0, form B sent;
              Gate 2 C-18)".
  P:114-117   the line meaning: "un w50 tutto a 1 non e' mai un segno".

C-19 (sitting plan overclaim) - APPLIED
  P:40-42     "la configurazione del VL805 ha dato il segno previsto (w50; un'ipotesi e una nostra regola: non e' la
              prova che il firmware sia stato caricato, Gate 2 C-19)".

C-20 (the reader's H9b rule; D6.2 (3)) - APPLIED
  S:642-649   the reader: "H9b CONFIRMED only if pre=0, w50 differs between L8 and a notify line, and L11 alive=1 ...
              pre=0 with no change on any notify line: "H8/H9b NOT SEPARABLE" ... NOT-REACHED in every other case
              (pre=1 included)".
  S:545       L9's text no longer states the rule ("H9b judged by the reader (section 8) from L8, L9/L10 and L11").
  A:345-350   D6.2 (3): "That outcome does NOT refute H9b ... the reader prints "H8/H9b NOT SEPARABLE", and H9b is
              CONFIRMED only with pre=0, a change, and the controller then alive".
  P:86-89     the accepted cost (2): "da questo avvio non si sapra' se ... (il programma scrive "H8/H9b NOT SEPARABLE":
              non smentisce la nostra regola, Gate 2 C-20)".
  P:114-117   the line meaning: "la nostra regola e' CONFERMATA solo se w50 cambia e poi il controller vive".

C-21 (K9d's killer) - APPLIED: M9 (e) named in all three places
  S:752-753   10.3's self-test bullet: "M9 (e) must fail it ... M9 (b) no longer covers it after the C-10 rework".
  S:754       "K9d is killed by M9 (e) alone".
  S:822       the K9d mutant row: "M9 (e) (... M9 (b) does not cover it, Gate 2 C-21)".

N-9  S:795    T-SEQ: the bare "CNR stuck" and "HCRST stuck" entries of revision 1 removed; the detailed ones marked "the
              one CNR-stuck scenario, merged" and "the one HCRST-stuck scenario, merged".
N-10 S:748-750 M9 (e): "usbp_prop is named in no file of the set, .c or .h, other than usb_probe.c and its one
              declaration in usb_probe_hw.h".
N-11 S:642-645 the reader's H9a rule: CONFIRMED (evidence met, alive=1, w50 >= threshold), INFO with the values in
              every other case reached ("no REFUTED is claimed"), NOT-REACHED with no notify line.
N-12 A:330-331 H9a: ":30 defines the quirk threshold 0x0138C0 and :471-472 compare the word against it".
N-13 S:800    T-STRUCT (f): "in usb_probe.c, usb_probe.h, pcie_rpi4.c and usb_probe_hw.h anywhere (usb_probe.h added,
              Gate 2 N-13)".

Also fixed while there (found re-reading, not a finding): revision 3's edit had joined the H17 sentence onto the E1
bullet of the reader; H17 is its own bullet again, S:650, E1 at S:651-652.

Status and logs: A:4-7 and A:12-13 (status: revision 4; next the mechanical check); A:599-605 (revision log); S:4-9
(status); S:899-904 (revision log); P:4-5 (revision 4); RD:4-9 (status) and RD:80 (Gates table); ST:14 and ST:73.
