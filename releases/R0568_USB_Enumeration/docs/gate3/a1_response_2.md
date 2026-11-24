R0568 - ADR-0090 AMENDMENT A1: RESPONSE TO THE BLIND GATE 2, ATTEMPT 2 (narrow; docs/gate3/a1_blind_review_2.md)
===========================================================================================================

Date: 2026-11-24. By the gate-new-mechanism-implementation subagent (Opus 5.5, claude-opus-5-5; effortLevel "high"),
on r0568-gate0 at dd12eb20. Texts only; nothing built. Every finding disposed by id. "D3" = draft 3 of
docs/adr_0090_a1_draft.txt; "88A2" = draft 2 of docs/adr_0088_a2_draft.txt; "DELTA3" = draft 3 of
specs/usb_host_rev5_delta.txt; "SHEET" = docs/gate3/sitting_plan_a1.txt; "RAT" = docs/gate3/ratifica_a1.txt.

BLOCKING
--------
B-3  ACCEPTED; fixed by the coordinating session at 80c8f687 (B-2's options and the C-4, N-9 and C-1 questions and
     options recorded verbatim in Italian as put, with the N-9 question's two defects). D3's status now says the answers
     are recorded verbatim, the attempt-1 follow-up's questions in Italian as put at 80c8f687, with two defects of the
     X-3 question and two of the N-9 question; RAT's sentence "con le domande e le opzioni parola per parola" now cites
     80c8f687 and is true.

CONDITIONS
----------
C-1  ACCEPTED. One grading everywhere: that the pre-1.2 text existed, [PRIMARY]; that it is MARKED REMOVED, [INF] (read
     from the PDF's geometry, not a rendered page); that the VL805's xHCI 1.0 carried it, [INF]. Applied in D3 Context 4
     and A1.3.5, 88A2 ("The primary text cited beside it"), SHEET's speeds paragraph, and RAT point 2.
C-2  ACCEPTED, grounded in precedent. 88A2 now quotes S2's term verbatim ("every fact is confirmed on the board before
     anything is built on it", ADR-0088:65) and states the reading as its established application: the image whose
     sitting reads the fact may carry the code that rests on it, the fact [HYP] until read; nothing beyond that image is
     built on it. Precedents, both ratified: ADR-0089's probe image carried the PCIe bring-up resting on Linux's facts
     (H1 "Linux bcm2711.dtsi:552-557", H3 "Linux :152, :155", docs/adr/0089-native-usb-board-probe.md:521, :523), read
     at S1; ADR-0090's S2 image carries VLI_HUB_TT_QUIRK at [HYP] (H27, "[HYP] rpi-6.12.y xhci-pci.c:30, :471-472,
     xhci-ring.c:3696-3736", adr_0090_draft.md:920), read at S2. The word "unchanged" stays true: no term is altered.
C-3  ACCEPTED. DELTA3 A30 fixes literals: N33 (a) PSIC 2, 0x00050034 (PSIV 4, 5 Gb/s) and 0x000A0035 (PSIV 5, 10 Gb/s):
     no 480 Mb/s, no PSIV 1 or 2, no 1.5 or 12 Mb/s, so only guard (i) decides it and K57 is killed by it; N33 (f) PSIC 2,
     0x01E00023 and 0x01E00024 (two 480 Mb/s dwords, PSIVs 3 and 4): only (i)'s "more than one" decides it. Every N33 case
     now has its literals.
C-4  ACCEPTED. RAT point 2 gains a line disclosing the N-9 deviation: his option said "la riga di avvio mostra la parola a
     14h"; the witness is in the "[USBH] psi" record line, written by core 3 and printed by core 0's drain at the next
     status line, in the same log (core 3 prints no boot line). RAT also discloses the question's other defect (its
     "il testo principale e Linux dicono da 10h": the text is contested, N-7).
C-5  ACCEPTED. DELTA3 A33: the preconditions name ADR-0088 Addendum A2.

NOTES
-----
N-1  ACCEPTED. DELTA3 B3 "the psi and addr records"; B6 (a) "A14-A18b lines"; N35 "the H20/H31 NOT SEPARABLE signature";
     D3 Consequences "N33 (a)-(i)" -> "N33 (a)-(j)" (it read (a)-(i); "K55-K70" already right).
N-2  ACCEPTED. SHEET's outcome row matches the reader's rule: no LS/FS device addressed, at least one abandoned at E6, the
     hub present.
N-3  ACCEPTED. SHEET's example replaced: H30 can be refuted beside a PASS when the HS PSIV is not 3 or psic is not 1.
N-4  ACCEPTED. RAT and SHEET grade "1.2c non definisce questi valori quando PSIC non e' zero" as [DEDOTTO, nelle parti
     lette]; D3 Context 4's CONCLUSION and A1.3.5 say "in the parts read (INV)".
N-5  ACCEPTED. D3 A1.3.3 records the accepted cost: a controller whose PSIs state exactly Table 7-13's values (FS PSIV 1 at
     12 Mb/s, LS PSIV 2 at 1.5 Mb/s) is DEAD "psic" under guards (ii) and (iii); this board is not such a controller
     (S1b: PSIC 1).
N-6  ACCEPTED. DELTA3 B5 names each scenario's mechanism: evidence 0 after both forms by R0567's S.w50_still
     (fake_xhc.h:40); both forms unrecognised by R0568's mailbox-fake field alone; R0567's S.unrecognised_a
     (fake_xhc.h:39) is not used by T-BOOT, so each case has one mechanism.
N-7  ACCEPTED. The 10h basis regraded in D3 Context 4, A1.3.2, A1.3.6 and DELTA3 A7: Figure 7-1's FIRST row ("13-10H")
     and the lineage [HYP] read 10h; its last row "(PSIC*4)+10H" and p.481 agree with 14h; Table 7-10's title covers
     either; the p.483 note says 0Ch (excluded by the board). The text is CONTESTED; 10h is a [CONV] resting on that row,
     the lineage and his N-9 a, and the witness keeps the 14h reading observable.
