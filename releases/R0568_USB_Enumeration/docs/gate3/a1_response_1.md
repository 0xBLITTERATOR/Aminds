R0568 - ADR-0090 AMENDMENT A1: RESPONSE TO THE BLIND GATE 2, ATTEMPT 1 (docs/gate3/a1_blind_review_1.md)
====================================================================================================

Date: 2026-11-24. By the gate-new-mechanism-implementation subagent (Opus 5.5, claude-opus-5-5; effortLevel "high"),
on r0568-gate0 at 77874772. Texts only; nothing built. Every finding is disposed by id. "D2" = draft 2 of
docs/adr_0090_a1_draft.txt; "DELTA2" = draft 2 of specs/usb_host_rev5_delta.txt; "88A2" = docs/adr_0088_a2_draft.txt
(new); "SHEET" = docs/gate3/sitting_plan_a1.txt; "RAT" = docs/gate3/ratifica_a1.txt.
His answers to the review's questions (docs/gate3/risposte_a1_impact.md, end), as received: B-2 "a: aggiunta
all'ADR-0088 (Recommended)"; C-4 "a: fermare il controller (Recommended)"; N-9 "a: fermare il controller
(Recommended)"; C-1 "a: no, si scrive NON SEPARABILE (Recommended)". C-5 was not put to him: the coordinating session
keeps the flip scan's ratified "passes".

BLOCKING
--------
B-1  ACCEPTED; fixed by the coordinating session at 1e110ee9 (X-3's question, options and answer verbatim, with two
     defects of the question). D2's status, DELTA2's "Why" and RAT now cite that record and both defects: RAT no longer
     states the p.597 removal as fact (N-10) and no longer calls an Address Device failure a refutation of the
     convention alone (C-1).
B-2  ACCEPTED; his (a). 88A2 drafted: ADR-0088 Addendum A2 (the next free number: R0568's ratified Addendum A1, USB 3.2
     §8.9, is not yet placed in docs/adr/0088-*.md, so A2 follows it), adding ONE S2 subject at the existing pins and S2's
     terms: the Slot Context Speed value a driver writes for a low- or full-speed device behind a high-speed hub,
     including whether it consults the PSI dwords for it. xHCI 1.2c Appendix I.4.8's pre-1.2 text is cited as S1 (the
     text existed: PRIMARY; read from the PDF's geometry: the grade carried; that the VL805's xHCI 1.0 text carried it:
     INF). D2: A1.3.5 grounds the [CONV] in 88A2's subject and in I.4.8; Context 5 names 88A2; the false "Not amended:
     ADR-0088 ... no new source admitted" is replaced by "Amended: ADR-0088 by Addendum A2"; H30's Circle-comment
     witness is DROPPED (the comment describes the VL805's capability content, outside every S2 subject; H30's witness is
     the p.482-483 note alone, PRIMARY for the form only). The question put to him: RAT D1 covers 88A2.

CONDITIONS
----------
C-1  ACCEPTED; his (a), no separator. D2 A1.6: on the signature the reader prints "H20/H31 NOT SEPARABLE" (H23 and the
     TT parent fields of D10.5 named in its meaning), not REFUTED, after R0567's "H8/H9b NOT SEPARABLE"; H31 CONFIRMED
     and "mixed" as below (C-2). R-USB-LSFS-SPEED's trigger: "S2 reads H20/H31 NOT SEPARABLE -> a corrective release
     whose first step is to separate the causes (his decision then)". DELTA2 A23; SHEET's H31 paragraph and its outcome
     row; RAT. The BSR = 1 retry is recorded under Alternatives as refused by his answer.
C-2  ACCEPTED, by a stronger means than the review's literal fix (disclosed): a new 32-byte record "addr", written by
     core 3 at E7 when the Output Slot Context reads Addressed, carries slot, USB address, the Slot Context Speed written
     (sctx) and the speed class. H31 CONFIRMED = every LS/FS hub-port reset record is followed, before the next reset
     record, by an addr record with sctx 1 or 2; the Competition Pro's rd=dropped path (N2) has its addr record, so it
     counts. The review's fix (no E6/E7 abandonment attributed) would also count a device that disconnects before
     Address Device as addressed; the record does not. dev's sctx= (draft 1's A19) is DROPPED (the addr record carries
     it). DELTA2 A18b, A23; T-READ2 case (j) on N2's transcript expecting H31 CONFIRMED; reader mutant K70.
C-3  ACCEPTED. SHEET's PASS definition no longer includes "H30 e H31 confermate"; H30 and H31 are stated as
     expectations ("atteso"), outside the verdict, as A1.5 says (no PASS rule changes).
C-4  ACCEPTED; his (a). D2 A1.3.3: DEAD "psic" also when any PSI dword defines PSIV 1 or 2 (the convention's values;
     p.481 makes the controller's IDs binding). His decision, not a session choice. DELTA2 A7; N33 case (h) (one PSI,
     480 Mb/s with PSIV 1, 0x01E00021 -> DEAD psic) and (i) (PSIC 2: 0x01E00023 plus a 5 Gb/s PSI with PSIV 2,
     0x00050032 -> DEAD psic); mutant K68.
C-5  ACCEPTED; the flip scan keeps its ratified "passes". D2 A1.4 and DELTA2 A26, A32 narrowed to check_den_worker.sh;
     his F-1 answer is not extended. AT-4 now reads: "the den scan adds no new rejection on U's ELF (F-1 recorded
     separately); the flip scan ... pass(es) on U's ELF" as ratified.
C-6  ACCEPTED. DELTA2 B5: T-BOOT's usb0_prop is bound to R0568's OWN mailbox fake (in test_usb0_boot.c; R0567's
     fake_xhc.c is included, not edited): on a recognised reply it forwards to R0567's fake's notify model (fake_xhc.c
     :606-631, so the 0x146 is set); in a new scenario both forms are answered unrecognised -> FAIL B6 "no firmware
     evidence", then "> D disable", "boot disable cmd=0x00000000 why=start2", start=2 (expected lines; R0567's end rule
     does not see it, the handler having set nothing). Mutant K69: the flag set only on a recognised reply (killed by
     those expected lines). The "not a mutant" note is narrowed to the unconditional after-the-call variant.
C-7  ACCEPTED. D2 A1.2 and DELTA2 A5, A16: the bar0 line is printed once B7's pre-sizing write is made, after B7 ends
     or FAILs, with "-" for every value not reached: "[USBH] boot bar0 cmd0=<w/r> pcie=<0x%08x|-> size=<0x%08x|->
     cmd=<0x%08x|->"; with the link down at B7's first access: FAIL B7 "link lost", no bar0 line. G1 and T-BOOT's
     expected lines fixed ("bar size": "boot bar0 cmd0=0x00000000/0x00100000 pcie=- size=<the sized value> cmd=-",
     then "boot FAIL B7 reason=bar size", then the disable). D2 A1.1 and DELTA2 A6 reworded: "before B7's
     memory-and-bus-master write".

NOTES
-----
N-1  ACCEPTED. D2 Context 4 cites Figure 7-1 (p.480): the first PSI dword at "13-10H", the last at "(PSIC*4)+10H"
     [PRIMARY], with Table 7-10's title; the 10h offset is no longer graded [CONV] but [PRIMARY] (two statements of the
     text against p.481's and p.483's wording), the inconsistency still stated.
N-2  ACCEPTED. PSIE's "base 10 exponent times 3" is Table 7-10's own text: D2 Context 4 grades the bit-rate formula
     [PRIMARY].
N-3  ACCEPTED. D2 Context 5 and 88A2 cite the rpi tree by blob: xhci-pci.c 0757c969, xhci-mem.c 3613d9b6 (the
     reviewer's git hash-object), "rpi-6.12.y dcc3a57b" kept as ADR-0088's pin, the held extract's commit stated as not
     verified.
N-4  ACCEPTED. D2 A1.3.5: "a HS device behind a hub takes the HS PSIV" marked [CONV] (the same unspecified case); S2
     does not exercise it (no HS device behind the hub in the plan).
N-5  ACCEPTED. D2 A1.1: "no handler touched the device before the notify" is [OBS] for this board: the device's Command
     read 0x00100000 before the notify at S1 (C2 L8) and S1b (L8: "vl805 pre ... cmd=0x00100000", capture line 32).
N-6  ACCEPTED. D2 A1.7 gains a note at spec 8 V's C1 row ("H12.PSIC=0", usb_host.md:700): not applied (V is the stacked
     case's, which did not arise, I-6); A1.3 replaces the part. DELTA2 A23b.
N-7  ACCEPTED. DELTA2 A7 (and D2 A1.3.2): with Next = 0 the extent is unknown and NO witness dword is read; the PSIC
     dwords are read as the field gives them.
N-8  ACCEPTED: the "read past the capability" violation is DROPPED (DELTA2 B1); K63 stays killed by N33 (e)'s golden
     (DEAD xecp expected; without the bound the worker reads on and ends RUN or DEAD psic).
N-9  ACCEPTED; his (a), strict 10h: D2 A1.3.2 states his answer; a 480 Mb/s PSI only at 14h is DEAD "psic", the
     witness at 14h shown in the psi record. Disclosed wording: his option said "on the boot line"; core 3 cannot print
     boot lines (U11) and core 0's boot lines end before core 3 starts, so the witness is in the "[USBH] psi" record
     line, printed by core 0's drain at the next status line - on the same capture. The tolerant variant is recorded under
     Alternatives as refused.
N-10 ACCEPTED. RAT carries the grades: the p.597 removal "[INF: letta dalla geometria del PDF, non da una pagina resa]",
     the lineage "[HYP]", the note's PSI form "[PRIMARY per la forma]".
N-11 ACCEPTED. RAT lists the register changes (R-USB-PSIC closed; R-USB-LSFS-SPEED, R-USB-XHCI-ERRATA new; H30, H31;
     R-USBP-RCRESET annotated) and AT-4's reading (den scan only; the flip scan as ratified).
N-12 ACCEPTED. DELTA2 drops A9 (E2 is already inside "any E1a-E8 failure").

FOUND BY THE SESSION WHILE APPLYING (not a review finding; recorded, not silently corrected)
-----------------------------------------------------------------------------------------
S-1  Draft 1's N33 (d) gave its LS and FS dwords PSIV 2 and 1 (0x05DC0012, 0x000C0021). Under C-4's new guard those
     PSIVs fire DEAD psic first, so K60 (the LS/FS bit-rate guard removed) would have SURVIVED. DELTA2 gives them PSIVs 5
     and 6 (0x05DC0015, 0x000C0026), so only A1.3.3 (iii) decides the case; the T-ENC-U decoder literals keep the PSIV 1/2
     forms as decoder tests only.

Not changed by this response: A1.1's rule, A1.2's write, A1.3's HS rule and the LS/FS convention's values, the S2
sitting's one boot and its devices, the class (i) items.
