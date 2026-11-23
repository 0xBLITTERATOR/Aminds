R0568 - GATE 2 ATTEMPT 3: DISPOSITIONS (revision 4 of ADR-0090 and the spec), FOR THE MECHANICAL CHECK
=====================================================================================================

Date: 2026-11-23. Answers docs/gate2/blind_review_3.md (narrow, blind, Opus; BLOCKED on B3-1; C3-1..C3-6; N3-1..N3-6).
EVERY FIX IS APPLIED EXACTLY AS THE REVIEW SPECIFIES IT; where the review offered alternatives, the coordinator's picks
are used (listed below), and no other alternative is chosen. Texts only: no src/ change, no build, no verify, nothing on
the board; one primary page re-read (USB 2.0 §9.2.6.1, p.274, from the pinned text layer, for the quote of C3-1).

The coordinator's picks among the review's alternatives:
  B3-1  the table closed over consequences: C2 counts only while st=run AND uses C1's parts; T1 = C1's parts + its own;
        T2-T6 = T1's parts + their own; the rule stated; T-READ2 (e) rebuilt from T-ENUM N23's MaxSlots-4 transcript; K53.
  C3-1  §9.2.6.1 quoted, the reading [INF], the worst case disclosed, AND a [CONV] cap per control transfer: the lower of
        the per-packet figure (50 ms x n or 500 ms x n per the source) and 10 s, the cap's reason stated; a clause in
        sheet line 18.
  C3-4  T2, T3 and T5 given the part "H9a.w50-is-version".
  N3-3  row 4b classified as an AMENDMENT of ADR-0081 D2.2, listed in sheet line 13 and in "DA DECIDERE".
Every other finding as written.

File keys (under releases/R0568_USB_Enumeration/ unless named; line numbers at this revision's commit):
  A = docs/adr_0090_draft.md   S = specs/usb_host.md   P = docs/gate1/sitting_plan.md   Q = docs/gate1/ratifica.md
  D = R0568_USB_Enumeration.md M = NATIVE_USB_INPUT_MILESTONE_STATE.md (repository root)
  Status lines: A:4, S:4, Q:17 (the third "Aggiornato" paragraph), D:4, M:74. Revision logs: A:1075, S:1126.

BLOCKING
--------

B3-1 the VOID table closed over consequences.
  A:864        D15.5 (a): "caught by (c)'s VOID" now made true "also when the refuted part makes the controller DEAD"
  A:873-877    D15.5 (c): "THE TABLE IS CLOSED OVER CONSEQUENCES" - the rule "A ROW THAT NEEDS THE CONTROLLER RUNNING USES
               C1's PARTS, AND A ROW THAT NEEDS THE HUB USES T1's"; C2 only while st=run with C1's parts; T1 = C1's + its
               own; T2-T6 = T1's + their own
  S:667        row C2: "polls grows in every status window IN WHICH st=run"
  S:701        V: "C2 -> C1's parts"
  S:702        V: "T1 -> C1's parts + H12.USB2-protocol-present, H15"
  S:703        V: "T2, T3, T5 -> T1's parts + H14, H15, H9a.w50-is-version"
  S:705        V: "T4, T6 -> T1's parts + H14, H15"
  S:707        V: "THE CLOSURE RULE" stated
  S:921        T-READ2 (e): boot 2 BUILT FROM T-ENUM N23's MaxSlots-4 TRANSCRIPT, C1, C2, T1-T6 all failing, all VOID
  S:1050       K53 "the V table not closed", killed by T-READ2 (e)
  Q:101        his line 15: "E vale anche per le conseguenze ..."
  P:127-130    the sitting plan's VOID paragraph: "Vale anche per le conseguenze (Gate 2 B3-1)"

CONDITIONS
----------

C3-1 the 5 s limit.
  A:748        D13.5: §9.2.6.1 quoted ("USB sets an upper limit of 5 seconds ... described in the following sections."),
               the reading marked [INF]
  A:752        THE WORST CASE disclosed (n = 256, 128 s, doubled by the retry, the queue served in order)
  A:754        THEREFORE A CAP [CONV]: the lower of the per-packet figure and 10 s; the cap's reason (twice §9.2.6.1's 5 s)
  A:757        the clock starts at the doorbell; host scheduling falls inside the bound
  A:962        conventions row
  S:452        6.5: §9.2.6.1 quoted, the reading [INF]
  S:454        6.5: "AND EACH IS CAPPED [CONV]", the lower of the figure and 10 s, the reason
  S:456-457    6.5: the worst case disclosed
  S:458        6.5: the clock from the doorbell write; scheduling inside it
  Q:115        his line 18: the clause "e con un tetto di 10 secondi per trasferimento ..."
C3-2 the unread part of the assembly.
  A:292        U2: the file-wide counts (one bl; branch targets labels) over the WHOLE file
  A:310-311    U5: the WHOLE block as EXACTLY SEVEN instructions (mrs, and, and, mov, orr, msr, isb); EMPTY under D5.5
  S:285        U2: "U2's FILE-WIDE COUNTS ... over the WHOLE file"
  S:300        U5: "EXACTLY SEVEN instructions, in this order"
  S:303        U5: "EMPTY under ADR-0090 D5.5's fallback"
  S:307        U6: "wfe in the assembly only at uw_loop and uw_idle (ADR-0090 D4 U6's clause)"
  S:330        MU5d "the isb ... removed (U5 alone)"
C3-3 K45.
  A:313        U5 "compares against FIXED LITERALS written in the check, not against the header"
  S:304        U5: "The literals are FIXED IN THE CHECK, not read from usb_cells.h"
  S:1038       K45 mutated to 0x10000 (assembles as `and x0, x0, #0xfffffffffffeffff`), killed by T-ENC-U and U5
C3-4 NOT SEPARABLE and H9a's second use.
  A:931        the P2 table's H8/H9a/H9b row aligned with D15.4 (NOT SEPARABLE, H9a INFO, pre = 1 do NOT block; "P3 waits"
               kept only for FAIL S7) and the part "H9a.w50-is-version" used by T2, T3 and T5
  S:703        V: T2, T3, T5 use H9a.w50-is-version
  S:710        V: how H9a.w50-is-version counts (CONFIRMED or INFO stands; REFUTED or NOT-REACHED does not)
C3-5 the failed disable.
  A:511        D8.1: "IF THE DISABLE ITSELF FAILS" - the hub and its subtree abandoned, the hub's upstream port disabled
               recursively up to a root port's PED write, then the token released; a root port's PED read back, DEAD "ped"
  A:963        conventions row
  S:506        6.6: "IF THE DISABLE FAILS (revision 4, Gate 2 C3-5)", the same rule
  S:583        6.12: the why "ped"
  S:949        N13's variant: "disable failing (C3-5)", hub and root cases
  S:1051       K54
C3-6 the marker.
  A:793        D13.7: the marker placed AFTER the link reads up and IMMEDIATELY BEFORE the Command write
  S:596        6.12: "up -> the marker "[USBH] > D disable" and uart0_tx_flush, IMMEDIATELY BEFORE the Command write"
  S:619        7.1: the marker's place

NOTES
-----

N3-1 A:203 (D1.1: the units built at -O3 -mcpu=cortex-a72, CMakeLists.txt:76; the three -O3 sources named), A:207 (the
     source clause "therefore a GUARD"); S:294 (U4: "the source clause is a GUARD", the -O3 sources named).
N3-2 A:777 (D13.7 (d): once a second in RUN and at each state change; during START at its entry and end), A:961
     (conventions row); S:593-594 (6.12, the same).
N3-3 A:86 (the Amends header: row 4b an amendment of ADR-0081 D2.2, row 4a's D8.3 named), A:1028 (row 4b: "AMENDMENT of
     D2.2"); Q:75 (line 13: "NOVE SUE RIGHE"), Q:79 (row 4a with D8.3), Q:81 (row 4b), Q:120 ("DA DECIDERE": rows 1, 2,
     4, 4a, 4b, 5, 7, 9 and 11).
N3-4 S:977 (N29's STALL variant: the LS keyboard's GET_DESCRIPTOR(HID report), N11's case).
N3-5 D:63 ("K1-K54 (with K45b and K46b-K46d)"); S:653 (the VOID header names parts); S:724 (the self-test's reader
     mutants K30-K33, K42, K51, K53); S:968 (N24's ".;" typo removed).
N3-6 S:305 (U5's matcher strips objdump's trailing comment, `mov x1, #0xb4 // #180`).

UNCHANGED: ADR-0088 Addendum A1; every decision and line not named above.

NEXT: the coordinator's mechanical check of exactly the lines above (the review: "If the fixes are applied as written, a
mechanical check of exactly those lines is enough"); then his ratification (docs/gate1/ratifica.md).
