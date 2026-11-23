R0568 - GATE 2 ATTEMPT 2: DISPOSITIONS (revision 3 of ADR-0090 and the spec)
===========================================================================

Date: 2026-11-23. Answers docs/gate2/blind_review_2.md (narrow, blind, Opus; BLOCKED on B2-1 and B2-2; C2-1..C2-7;
N2-1..N2-8; the design unchanged). Every finding is applied; none is disputed. Texts only: no src/ change, no build, no
verify, nothing on the board; one primary page read (USB 2.0 §9.2.6.4, p.274, from the pinned text layer, for B2-2).

The coordinator's direction, applied as THE SESSION'S CHOICE under his "ok avvia automaticamente e non chiedermi
conferma", recorded in ADR-0090's status as (xix)-(xxv) and changeable by him: B2-2 the per-packet bounds; C2-2 H17
dropped, the outcomes counted, VOID by part with P3's detail; C2-3 -fno-tree-switch-conversion, the aggregate rules,
.rodata* empty, D1.1 corrected, Gate 3's proof on the real units; C2-4 U5 against the AND forms, ADR U2 two masks, U2's
match narrowed; C2-5 the port disabled before the token is released, with the fake rule, a scenario and a mutant; C2-7
ClearTTBuffer on code 6 as well. C2-1 and C2-6 as written. N2-1 is choice (xxv). The scenario count is 32 (N1-N32): the
new cases are variants of N13, N16, N24 and N29, not new numbers.

File keys (under releases/R0568_USB_Enumeration/ unless named; lines at this revision's commit):
  A = docs/adr_0090_draft.md   S = specs/usb_host.md   P = docs/gate1/sitting_plan.md   Q = docs/gate1/ratifica.md
  D = R0568_USB_Enumeration.md M = NATIVE_USB_INPUT_MILESTONE_STATE.md (repository root)
  Status lines: A:4, S:4, P:4, Q:11 (the new "Aggiornato" paragraph), D:4, M:74. Revision logs: A:1033, S:1086.

BLOCKING
--------

B2-1 the RESULT-gate claim. Applied: the parenthetical deleted; D15.5 (a) now states that the hypotheses do not gate
  "[USBP] RESULT PASS" (ADR-0089 D8.6), so a part refuted or not reached at boot 1 is caught by (c)'s VOID. A:826, A:828;
  ratifica line 15, Q:88-89 ("Il segno ... NON basta da solo: le ipotesi non entrano nel RESULT"); the sitting plan P:124.
B2-2 the data-stage bounds. Applied (choice (xix)): every control bound per data packet, n = ceil(wLength / MPS): to a hub,
  50 ms with no data stage, else the Data TRB 50 ms x n then the Status TRB 50 ms (§11.24.1 p.447, quoted); to any other
  device, 50 ms with no data stage, else the Data TRB 500 ms x n then 50 ms (§9.2.6.4 p.274, quoted); the revision-2 "5 s
  overall" removed, §9.2.6.4 stating 5 s only for data sent to the device, which P3 never sends; each bound the source's
  own figure, not shorter. A:713, A:718, A:722 (D13.5), A:56 (choice), A:917 (conventions); S:436 (6.5), S:880 (T-ENC-U's
  worked bounds); Q:102 (his new line 18).

CONDITIONS
----------

C2-1 core 0's disable. Applied as written: (d) only with ctl.start == 1; a torn read neither equal nor different; core 3
  publishes stat at least once a second and at every state change; the 4.2 s START versus 10 s argument written in; (b)
  consistent with the pending rule (written at once if the link is up, else pending); the pending line printed only on
  entering the state or a change of the link reading; start = 2 before B7 sets nothing. A:743, A:747 (D13.7 (d)), A:740
  ((b)), A:756 (the pending line); S:569-576 (6.12), S:355 (B9), S:863 (T-BOOT's scenarios, start 2 before B7 and the
  torn read), S:1007 (K48), S:1008 (K49); Q:59 (his line 10).
C2-2 the stacked case. Applied (choice (xx)): H17 dropped from P3's dependencies (P3 prints it), its mislabel fixed; P3's
  B steps rest on "S1 RESULT PASS with P2's code unchanged", so H9a INFO, "H8/H9b NOT SEPARABLE" and H9b NOT-REACHED with
  pre = 1 do not block them; INFO counts as its printed value; the W-step dependencies split by part (H11, H12); VOID only
  when a failing row uses a part that does not stand; the VOID line prints the row's own FAIL detail; D15.4's split (text
  change to him, value change in a convention to Gate 3) carried into D15.5 (a). A:808, A:813 (D15.4), A:824, A:832,
  A:836 (D15.5), A:889, A:893, A:894 (the P2 table), A:59 (choice); S:240 (usbh_hw_pa [P2:H13]), S:340 (B1-B4), S:672,
  S:679, S:686 (row V: the parts, how readings count, the VOID line), S:887 (T-READ2 (e): VOID by MaxSlots, FAIL by
  MaxPorts, P1 on RESULT alone), S:1010 (K51); P:126.
C2-3 .rodata. Applied (choice (xxi)): -fno-tree-switch-conversion added; no automatic aggregate with a non-zero constant
  initialiser, no zero-initialised one above 16 bytes [CONV]; U4 requires every .rodata* section of the four objects to be
  of size 0 by objdump -h; D1.1's claim corrected, citing the reviewer's probe; AT-4 makes Gate 3 prove it on the real
  units. A:190 (D1.1), A:292 (U4), A:61 (choice); S:118 (CMake), S:291 (U4's check), S:318 (MU4c), S:1025 (AT-4),
  S:1003-1005 (K46b-K46d).
C2-4 U5, MU5c, U2. Applied (choice (xxii)): U5 and MU5c read the disassembled `and xN, xN, #0xffffffffffffff03` and
  `and xN, xN, #0xfffffffffffdffff`; ADR U2 names two masking instructions; U2 checks the control-flow skeleton only and
  does not read the block between uw_go's b.ne and uw_loop, so MU5b and MU5c fail U5 alone. A:278, A:281 (U2), A:296 (U5);
  S:260 (5.2's note), S:280 (U2), S:293 (U5), S:319 (MU5c).
C2-5 the token on abandonment. Applied (choice (xxiii)): a device abandoned while it holds the token has its port
  disabled first - root port PED written 1 (xHCI p.372), hub port ClearPortFeature(PORT_ENABLE) (USB 2.0 p.451) - then
  the token is released; the fake stops counting a disabled port's device at address 0; N13 extended (hub and root
  variants) and K47. A:492 (D8.1), A:700 (D13.3); S:485 (6.6's "Abandoned"), S:850 (the fake), S:912 (N13), S:1006 (K47);
  Q:62.
C2-6 his sheet. Applied as written: line 13 now lists every Amends row that amends a ratified rule of his - rows 1, 2, 4,
  4a, 5, 7, 9 and 11 - and names the rest as dated notes; the "DA DECIDERE" paragraph names line 9 and those eight rows;
  the header says that of attempt 1's rows the NEW ones touching his rules were 9 and 17 (line 6 already did); the
  scenario count 32 in line 14 and the Release Document. Q:70 (line 13), Q:106 ("DA DECIDERE"), Q:13 (the first header's
  last sentence), Q:11 (the second header), Q:82 (32 scenari); D:58.
C2-7 ClearTTBuffer on a STALL. Applied (choice (xxiv)): sent after every control-pipe halt of a LS/FS device behind the
  TT, code 6 included, harmless by p.452 ("It is not an error ... functional no-operation"), the [INF] that a STALL
  completes its split stated beside it. A:586 (D9.7), A:696 (D13.2), A:67 (choice); S:553 (6.11), S:939 (N29's STALL
  variant), S:1009 (K50).

NOTES
-----

N2-1 A:528 (D8.4: the two readings of footnote 106; nothing enumerated behind a hub of more than 14 ports, choice
     (xxv)); S:494 (H2), S:918 (N16: a 15-port hub); Q:47 (his line 8).
N2-2 S:201 (4.3: "as AMENDED by ADR-0090 Amends row 11", ADR-0079 D2.3 named); A:994 (row 11 names ADR-0079 D2.3).
N2-3 A:81 (the Amends header lists only the AMENDMENT rows; the annotations moved to "Annotates").
N2-4 S:258 (the .S uses usb_cells.h's USB_CNTKCTL_* constants), S:880 (T-ENC-U checks those constants), S:1000 (K45 on the
     header, killed by T-ENC-U and U5), S:1001 (K45b on the .S, U5 alone).
N2-5 S:353 (B9 covers B7a's "cmd readback").
N2-6 S:418 (the waiter resolved from its own completion event; Command Aborted or a Command Ring Stopped naming an
     unexecuted TRB means failed), S:931 (N24's abort-race variant), S:1011 (K52).
N2-7 A:757 (D13.7: up to one status window of exposure after the link recovers, disclosed).
N2-8 A:760 (D13.7), S:573 (6.12), S:595 (7.1): the marker "[USBH] > D disable" and uart0_tx_flush before each status-line
     configuration access.

UNCHANGED: ADR-0088 Addendum A1 (no finding); the hypothesis register's rows; the one-boot sitting and its sockets; his
D1 and D2; every decision not named above.

NEXT: a third narrow blind re-review on Opus of revision 3's changed lines against blind_review_2.md and this record;
then his ratification (docs/gate1/ratifica.md).
