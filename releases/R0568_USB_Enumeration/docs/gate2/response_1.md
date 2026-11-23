R0568 - GATE 2 ATTEMPT 1: DISPOSITIONS (revision 2 of ADR-0090 and the spec)
===========================================================================

Date: 2026-11-23. Answers docs/gate2/blind_review_1.md (blind, Opus; BLOCKED on B-1 (a)-(d); C-1..C-15; N-1..N-13; the
architecture's shape judged sound). Every finding is applied; none is disputed. Model in force: Opus 5.5 (a recorded
deviation for a coordinating step, rule 14). Texts only: no src/ change, no build, no verify, nothing on the board. One new
primary extract (DDI 0487 D24.10.15 EVNTIS), taken with pypdf from the pinned PDF (sha256 80d589a4...).

The coordinator's direction for six findings, applied as THE SESSION'S CHOICE under his "ok avvia automaticamente e non
chiedermi conferma", each recorded in ADR-0090's status as (xii)-(xvii) and changeable by him at ratification: B-1 (a)
EVNTIS cleared; B-1 (b) 50 ms per stage; B-1 (d) an amendment of ADR-0075 D5 naming the four cells, named in his sheet as
a change to a ratified rule of his; C-3 no request after a failed hub Configure Endpoint; C-7 -fno-jump-tables and no const
tables, U10 strict; C-14 interrupt IN kept in P3, disclosed as a scope move from P4's row. C-10 and C-11 are choice (xviii).

File keys (all under releases/R0568_USB_Enumeration/ unless named; line numbers at this revision's commit):
  A = docs/adr_0090_draft.md       S = specs/usb_host.md          P = docs/gate1/sitting_plan.md
  Q = docs/gate1/ratifica.md       D = R0568_USB_Enumeration.md   X = docs/gate1/ddi0487_md_cntkctl_evnti.txt
  M = NATIVE_USB_INPUT_MILESTONE_STATE.md (repository root)
  Status lines: A:4, S:4, P:4, Q:6, D:4. Revision logs: A:943, S:1021.

BLOCKING
--------

B-1 (a) EVNTIS. Applied: bit 17 cleared in the same msr; the field's text extracted and quoted (EVNTIS 0b0 "applies to
  CNTVCT_EL0[15:0]", "Otherwise: Reserved, RES0", reset UNKNOWN; D24.10.15, printed D24-11284). EVNTI 11 then means bit 11
  whatever FEAT_ECV is; the A72 TRM is not needed and not cited. A:131 (Context 6), A:266 (U5), A:309 (D5.2), A:38 (choice
  (xii)); S:253 (the assembly: bic #0xfc, bic #0x20000, mov #0xb4, orr), S:282 (U5's check), S:305 (MU5c), S:832 (T-ENC-U's
  literal: (read & ~0x000200FC) | 0xB4, 0xFFFFFFFF -> 0xFFFDFFB7), S:947 (K45); X:11 (the extract); Q:34 (his line 6).
B-1 (b) the hub request timeout. Applied as 50 ms PER STAGE, §11.24.1's three per-stage limits quoted. A:666 (D13.5),
  A:40 (choice (xiii)); S:416 (6.5).
B-1 (c) footnote 106. Applied: "ports above 15 not enumerated" is [CONV], resting on §8.9.2's 4-bit field (quoted), and
  footnote 106 is quoted for what it says (a field-15 routing rule for hubs over 14 ports), which P3 does not use. A:485
  (D8.4), A:831 (conventions row).
B-1 (d) Amends row 11. Applied: an AMENDMENT of ADR-0075 D5 as ADR-0084 row 3a amended it "for one cell", naming ctl (128),
  stat (384), logw (8,320), logr (128). A:378 (D6.4), A:904 (row 11), A:65 (the Amends line), A:41 (choice (xiv)); Q:77 (his
  new line 17, "CAMBIA UNA TUA REGOLA GIA' RATIFICATA"), Q:63 (line 13 points to it).

CONDITIONS
----------

C-1 pipe reset. Applied: xHCI p.116's sequence quoted; ClearFeature(ENDPOINT_HALT) after EVERY TSP-0 Reset Endpoint of a
  non-control endpoint, whatever the code; no ClearTTBuffer for a periodic endpoint. A:641 (D13.2), A:655 (D13.4); S:522
  (6.11); the device-toggle model S:801; scenario N30 S:888; mutant K44 S:946.
C-2 the default-address window. Applied: the token is taken before the reset (E1a, H8) and released at E8; the fake flags
  two devices at address 0 behind any hub or root ports. A:455 (D8.1), A:463 (D8.2); S:429 (E1a), S:433 (E3), S:481 (H8),
  S:805 (the model), S:891 (N32), S:912 (K10 re-pointed to the token's old place).
C-3 failed hub Configure Endpoint. Applied (no request; Disable Slot; abandon); the GetHubDescriptor failure path made
  consistent with it. A:511 (D9.3 (4)), A:43 (choice (xv)); S:472 (H3), S:467 (H2), S:807 (the fake's violation), S:890
  (N31), S:920 (K18); Q:41 (his line 8).
C-4 ClearTTBuffer. Applied: Table 11-18 quoted (bits 14:13 zero, direction 15 "1 = IN, 0 = OUT"); for EP0 the direction of
  the failed stage, per p.452 "as specified in the corresponding split transaction" [INF]; a busy-TT model, a scenario and
  a mutant. A:539, A:544 (D9.7); S:488 (H12, with wValue 0x8050 for address 5 and an IN data stage), S:809 (the busy-buffer
  model), S:885 (N29), S:945 (K43), S:832 (T-ENC-U's two wValues).
C-5 the event double-read. Applied: a civac and dsb before each of the two reads; a torn-event model writing the cycle
  dword first; a scenario and a mutant. A:359 (D6.2); S:386 (6.3), S:813 (the model), S:884 (N28), S:940 (K38).
C-6 usbh_state. Applied: _Alignas(128), padded, _Static_assert, an nm row. A:372 (D6.3); S:190 (4.2), S:667 (T-ID2's row).
C-7 jump tables and const tables. Applied as the coordinator directed: -fno-jump-tables on the four units, no const object
  of static storage and no string literal in them, nothing of theirs in .rodata, U10 strict with no .rodata allow-list.
  A:169 (D1.1), A:261 (U4), A:280 (U10), A:44 (choice (xvi)); S:116 (CMake), S:279 (U4 check), S:290 (U10 check), S:304
  (MU4b, MU10b), S:948 (K46).
C-8 LDAR. Applied: ctl.start is the shared block's first word, offset 0; the wait is `ldar w0, [x19]`; MU2 is unaffected (it
  plants a second bl). A:249 (U2), A:382 (D6.4's ctl); S:202 (4.3's layout), S:250 (5.2).
C-9 self-test isolation. Applied: U10 does not judge U9's window, so MU9 fails U9 alone; U11 is a summary rule and MU11's
  named set is {U3, U11}. A:278 (U10), A:282 (U11); S:291 (U10 check), S:293 (U11 check), S:299 (the self-test rule), S:304.
C-10 bus mastering after a core-3 fault or hang. Applied: core 0 disables (configuration space only) on DEAD, start 2, a
  latched core-3 fault in its smp late area, or polls unchanged over two windows while not DEAD; pending while the link is
  down, written at the first status line that finds it up, once; link loss on core 3 disclosed; the DEAD order the review
  found correct kept. A:677 (D13.7 (a)-(d)), A:690 (link loss), A:902 (Amends row 9a, ADR-0089 D8.4); S:536 (6.12, the flag
  and the four triggers), S:816 (T-BOOT's harness), S:941 and S:943 (K39-K41); P:99 (the sitting plan's safety note); Q:49
  (his line 10).
C-11 the stacked case. Applied: its own build-time tolerance rule (every [P2:Hn] CONFIRMED by S1, CHANGED by C's ratified
  text and re-proved, or NOT-REACHED by S1 but read by C's boot 1 before RESULT PASS; none refuted and left unchanged);
  read_s2.py --s1 runs C's read_s1.py on boot 1 and maps each PASS rule to its P2 hypotheses by a fixed table; a failing
  row resting on a REFUTED or NOT-REACHED hypothesis is VOID, and all-VOID gives VOID (exit 4), not repeated in that visit;
  a FAIL on CONFIRMED rows stays a FAIL. A:742 (D15.5), A:49 (choice (xviii)); S:636 (row V and the table), S:975 (AT-12),
  S:985 (14.0), S:839 (T-READ2 (e)), S:944 (K42); P:122 (the VOID table); Q:72 (his line 15); D:99 (the Release Document's
  AT-12).
C-12 reader rules on unconfirmed facts. Applied: T2 accepts three distinct HID devices, the class names INFO; T5 passes on a
  re-enumeration with reports > 0; the port difference is H22's row only. A:791 (H22 in the register); S:611 (T2), S:622
  (T5), S:633 (H22's reading), S:934 (K32 re-pointed: a replug with zero reports); P:81 (a same-port replug is PASS, H22
  refuted).
C-13 rule-L pins. Applied: (a) uses the pin the script holds at Gate 3's base commit; (b) compares U's ELF against B's own F
  ELF from T-ID2; a missing function counts as DIFFERS. A:768, A:771 (D16.3); S:743, S:748 (10.8).
C-14 a P4 item brought forward. Applied as the coordinator directed: kept, disclosed as a scope move from P4's row with what
  P4 keeps and what changes if he refuses. A:592 (D11.2), A:46 (choice (xvii)); Q:42 (his line 9, "SPOSTA UN PEZZO DI P4 IN
  P3").
C-15 core 0's isolation overstated. Applied in his wording: "non tocca mai i registri del controller; solo la
  configurazione PCIe, per spegnerlo". Q:26.

NOTES
-----

N-1  A:531 (D9.6 cites USB 2.0 §11.23.1, p.435).
N-2  S:720 (the variants are built at check_smp_release.sh:322).
N-3  S:714 (R0567's K9c anchor on "#ifdef AM_USB_PROBE", check_flip_mbox.sh:387 on r0567-gate0, re-cut to the widened
     directive; every R0567 mutant anchored on a widened line swept).
N-4  A:774 (D16.3: shared L2, DRAM and broadcast maintenance not covered by the structure check; S2's rule-L reading
     observes them).
N-5  A:716 (D14.3: at most 16 records, 512 bytes, one seqlock read of at most 8 tries per status line).
N-6  A:659 (D13.5: the command timeout 1 s, Gate 3 may lower it to ten times S1's largest latency; the restart after an
     abort by DB 0 at the TRB after the aborted one, p.93); S:400 (6.4).
N-7  S:379 (W12: the initial scan clears the change bits; a port holds one queue entry; never enumerated twice).
N-8  S:238 (usbh_hw_pa [P2:H13, H17]), S:352 (W3's HCRST after the notify, S1's S10).
N-9  S:435 (E4: stat.xfer zeroed at allocation), S:619 (T3's count from gone xfer= and the last x=); the gone record's
     xfer= field in 7.2.
N-10 M:74 (the P3 row: Gate 1 done, Gate 2 attempt 1 applied, next the narrow re-review).
N-11 A:927 (the Register's G-GIC / R-SMP-ASYNC row: an SError pending on core 3 is invisible; R-SMP-ASYNC unchanged).
N-12 S:335 (B7a: the Command register read back before B8).
N-13 Accepted as written (AT-11): no change.

ADR-0088 ADDENDUM A1 (docs/adr_0088_a1_draft.md): the review found it accurate (the pins confirmed, §8.9 p.279-280's
(q << 4) | p); no change.

WHAT IS NOT CHANGED: every other decision of ADR-0090 revision 1; the hypothesis register's other rows; the sitting's one
boot and its socket plan; his D1 and D2.

NEXT: a narrow blind re-review on Opus of revision 2's changed lines against blind_review_1.md and this record; then his
ratification (docs/gate1/ratifica.md).
