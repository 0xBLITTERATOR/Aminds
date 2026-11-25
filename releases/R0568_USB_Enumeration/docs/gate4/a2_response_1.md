R0568 - ADR-0090 AMENDMENT A2: RESPONSE TO THE BLIND GATE 2, ATTEMPT 1 (docs/gate4/a2_blind_review_1.md, c417f4fa)
==================================================================================================================

Date: 2026-11-25. By the gate-new-mechanism-implementation subagent (Opus 5.5, claude-opus-5-5), on r0568-gate0 at
c417f4fa. Texts only; nothing built or run. Every finding is disposed by id. "D2" = draft 2 of docs/adr_0090_a2_draft.txt;
"DELTA2" = draft 2 of specs/usb_host_rev6_delta.txt; "SHEET" = docs/gate4/sitting_plan_s2b.txt (bozza 2); "RAT" =
docs/gate4/ratifica_a2.txt (bozza 2). Every source the review cites was re-read by this session before the disposition:
usb_20.txt's page markers (PDF pages 76, 275, 280, 367, 392, 421, 456, 459), HID 1.11's text layer (PDF pages 63, 64, 72,
84, 85), xHCI 1.2c (p.372, p.376, p.413, p.416), the rpi Linux blobs (xhci-pci.c 0757c969..., xhci-ring.c dee30221...,
git hash-object), and the code anchors at the worktree (usb_enum.c, usb_hub.c, usb_boot.c, usb_cells.h).

The coordinator's note on B-3 (applied): if HID 1.11 F.3 holds, a boot keyboard sends reports when polled even with no key
events, so 545 s of silence on the receiver's if0 is evidence against the polling reaching it, and against FS periodic
delivery through this TT being proved; the joystick's drop explanation is [INF] too. D2's CONTEXT now says candidate (c),
an FS periodic fault on this controller and TT, is NOT excluded by S2; H34 is restated with two FS periodic witnesses (W1
the joystick's pipe after a correct enumeration, W2 the receiver's if0 under F.3), REFUTED - pointing to (c) - only when
both stay at zero while the mouse delivers, and states what follows (S2b fails; an investigation first, no design for (c),
because no admitted primary source describes one).

BLOCKING
--------
B-1  ACCEPTED. Every USB 2.0 page in D2 and DELTA2 is a PDF page, re-read: §11.17.1 PDF 392; §11.24.2.7.2.1 PDF 459;
     §11.24.2.7.1.1 and §11.24.2.7.1.2 PDF 456; §11.24.2.7.2.2 PDF 459; §11.20.4 PDF 421; §5.7.3 PDF 76; §11.12.4 PDF 367
     (new, DELTA2 A8). §11.20.4 is moved to the cc 36 clause (the TT's saved trans_err and ERR handshake), ERR -> cc 36
     graded [INF]. One refinement, recorded: "p.280" holds, as a PDF page, the sentence "If an unsupported or invalid
     request is made to a USB device, the device responds by returning STALL ..." - of §9.4, not §9.2.7; so the draft's
     page was right and its section wrong. D2 and DELTA2 now cite §9.4 PDF p.280 for the sentence and §9.2.7 PDF p.275 for
     the Request Error. The citation line says INV cites some pages by folio and that they are converted. (The ratified
     spec's own "USB 2.0 p.280" in 6.11 is therefore a correct PDF page; not touched.)
B-2  ACCEPTED. Table 6-10 (p.416) re-read: as Output, TR Dequeue "shall be undefined when the endpoint is not in the Halted
     or Stopped states". D2 A2.4 and DELTA2 A12/A13: deq printed last, INFO only, never used unless EP State is 2 or 3;
     the signature is EP State 1, n = 0 in two successive snapshots, enq one past its arming (its one TD posted) and no err
     record; "a TD never scheduled" is added to NOT SEPARABLE (D2 A2.4, H35); the fake writes TR Dequeue only on entering
     Halted or Stopped and a changing unrelated value while Running (B9); a reader case T-READ2 (o2) and its mutant K98.
     The sitting plan and RAT no longer mention a pointer. N-11's witness is cited with it.
B-3  ACCEPTED. Re-read: Set_Idle's NAK sentence and the 500 ms recommendation are on PDF p.63; F.3 on PDF p.84; F.4 on PDF
     p.85 under "Keyboard: Non-USB Aware System Design Requirements". D2 CONTEXT, A2.5, A2.6 and H35 corrected: the NAK is
     what Set_Idle causes and P3 sends none; the receiver's if0 (3/1/1, #24) is a boot keyboard that F.3 says reports when
     polled, so its silence goes against F.3 in any keyboard state; "a receiver NAKs while unpaired" is a [HYP] against the
     class text; draft 1's "exactly S2's silence" and "[INF from his answer]" are removed. H35 now reads the receiver's
     counts whatever --kbd says, and n > 0 on any of its pipes confirms FS periodic delivery through the TT (H34). F.3 and
     F.4 (with F.4's scope) are carried into RAT's question 2. The false "only for what D11.4 already cites" is replaced by
     ADR-0088:42's admission (S1 admits HID 1.11 for the boot keyboard and the class requests). The coordinator's
     consequence is applied as stated above.
B-4  ACCEPTED. Every DELTA2 anchor re-read at 079af466 (the review's table confirmed line by line: E12-E13 :562-567, E15
     :569-571, E16 :572, H9 :604-606, H10 :607, 6.8 :618-621, 6.10 :629-639, 6.11 :640-652, 7.2 :701-727, 8 :738-843, 9
     :844-872, 4.1 :190-217), plus the anchors draft 1 lacked (4.1's rows :200, :204-210; 7.2's if :719, hid :721, note
     :724; 8's usage :741, INVALID :748, T3 :773, U7 :783, H18-H31 :793; 11.3's N15 :1140; AT-10 :1315; 14's step 7
     :1344). The re-reading found one more defect, fixed: draft 1 named the new hub rule "H9a", a name section 8 already
     uses for a hypothesis (:816, :823); it is "H9r" in DELTA2.

CONDITIONS
----------
C-1  ACCEPTED, all five parts.
     - Debounce against removal: at a slot's free, a port with connection 1, its debounce over, not queued and without a
       child gets its J_ENUM (D2 A2.1 "THE ENUMERATION AFTER THE REMOVAL"; DELTA2 A9, A24); scenario N43, mutant K91.
     - Idempotence: the guard at usb_enum.c:323 extended to the running J_REMOVE (D2 A2.1; DELTA2 A9); N48, K96.
     - The change left from the reset: rule 1 now requires PORT_ENABLE 0 (PED 0 at root ports), grounded on
       §11.24.2.7.1.2 (PDF p.456: PORT_ENABLE set only by a reset, cleared by "Disconnect detection") and xHCI Table 5-27
       p.372 (PED cleared by a disconnect event); with the port enabled the change predates the reset: cleared, note
       cconn, child kept; N47, K95. The hub re-reporting a port while a C_ bit is set is grounded on §11.12.4 (PDF p.367)
       and named for Gate 3 to verify in the fake (the review's "not verified" item). "[INF, necessary]" regraded [INF].
       Draft 1's alternative "rule 1 requiring PORT_ENABLE = 0: rejected" is reversed with a dated note.
     - The U7 wait: HB_W_CLR (usb_hub.c:464-475) is named as a site of rule 1 (D2 A2.1 "THE SITES"; DELTA2 A7); N36 runs
       through it; K78 is reworded to it.
     - Root ports: N44, K92.
C-2  ACCEPTED. The late drop (a rule-1 detach of a device whose enumeration ended rd=stall with zero reports) puts its
     VID:PID on the dropped list - THE SESSION'S CHOICE (A2-vii), the per-port limit offered as its alternative (D2 A2.1;
     DELTA2 A9); scenario N45 (the change read 1,200 ms after the request), mutant K93. H32 REFUTED split into "genuine
     STALL" (no connection change on its port within 10 s) and "late drop" (a rule-1 detach follows). The cost of a
     genuine STALL stated: 1 s per armed interface, up to 4 s per device, the engine serialised (D2 A2.1; DELTA2 A5).
C-3  ACCEPTED. The hid record carries the request's completion code for rd=dropped and rd=stall (DELTA2 A13); H32
     CONFIRMED requires cc=6, and rd=dropped with another cc is INFO "drop not as STALL" (T-READ2 (r), K97). H33 CONFIRMED
     requires the reset, a NEW addr record and a dev record with the same VID:PID on the same port; REFUTED is a failed
     reset or address; a C_PORT_CONNECTION with PORT_ENABLE 1 is INFO "enabled, kept" (rule 1 does not apply to it); K89
     widened accordingly.
C-4  ACCEPTED. A2-v's consequence is put to him neutrally as RAT's question 3 with three options: (a) draft 1's text
     (T3 on two devices with --kbd no; R0568 could freeze without the keyboard having delivered; D15's T3 changed, part of
     the acceptance to P4); (b) --kbd no makes S2b INVALID, repeated once; (c) T3 on three devices whatever his statement,
     --kbd reading only the causes of a zero count. D2 is written with (c), stated as the form that changes the least
     ratified text, not as a recommendation; DELTA2 A14 says what changes under (a) or (b); SHEET's outcome table is
     written for (c) and says the keyboard row changes with (a) or (b). One wording throughout: "tastiera accesa,
     associata e usata". After B-3, --kbd gates only how zero counts are read (H35).
C-5  ACCEPTED. RAT: the joystick's drop and its STALL form are "la spiegazione più probabile, dedotta, non osservata" (the
     port's detach and attach are what is observed); question 2's option (a) has its reason and cost, option (b) its
     benefit (if the receiver waits for the request the keyboard could pass at S2b) and cost; "il protocollo cambia solo
     il formato" is labelled a deduction; F.3 and F.4 (with F.4's BIOS scope) are quoted. No option on the sheet carries
     "(Recommended)"; where the draft is written with one option, the sheet says so and why.
C-6  ACCEPTED, the first form: H35 NOT-REACHED "capture short" when the capture holds fewer than two epst snapshots at
     t >= 120 s; section 8's INVALID rules (ratified, ending at 120 s) unchanged. SHEET asks at least ten minutes and says
     the diagnostic lines are needed to at least three minutes.
C-7  ACCEPTED. The figures re-derived from usb_boot.c:483-484 and :1185 (512 bytes and 16 records per status line): an
     epst line is about 73 bytes, 96 at most, so 5 to 7 a status line, the byte budget binding; 32 records take 5 to 7
     status lines; S2b's six pipes one, two at most. The worst case against the 256-record ring (usb_cells.h:32): S2's
     tree wrote 30 records; a full tree of 8 slots with at most 8 interfaces each, at most 144, plus a snapshot's 32, is
     176 < 256 with nothing drained in between; beyond it the loss is counted (stat.lost, the lost line, G1).

NOTES
-----
N-1  ACCEPTED: "2.4 GHz" dropped (dated note in D2's CONTEXT).
N-2  ACCEPTED: the 84-byte configuration = 9 + 3 x (9 + 9 + 7), three interfaces with one endpoint each [INF, arithmetic]
     (D2 CONTEXT); with all three armed, ifx logs nothing for it at S2b, and the if record of if2 carries what INV section
     5 asked (D2 A2.3). F4's configuration is 84 bytes as #23 (DELTA2 B9).
N-3  ACCEPTED: ifx's endpoint fields read "-" from neps = 0 or ep = 0, never from mps = 0 or bInterval = 0 (D2 A2.4 (1);
     DELTA2 A13).
N-4  ACCEPTED: SHEET's outcome table gains the rows: the joystick failing with H32 REFUTED (either branch); H35 REFUTED
     "fermo" (halted); the mouse failing; and H34 REFUTED (FS witnesses both at zero).
N-5  ACCEPTED: "come in S2" removed from SHEET's replug step; the after-questions ask which socket he used for the replug
     at S2b (and at S2, if he remembers); H22 reads his answer (D2 A2.7; DELTA2 A14).
N-6  ACCEPTED: B9's "never an S2 source" replaced by "built from the primary texts and S2's observations, no ADR-0088 S2
     (secondary) source used"; F3's cc 36 for an absent device is graded [CONV, from one boot's observation, its cause
     INF, candidate (c) not excluded] (D2 A2.8; DELTA2 B9).
N-7  ACCEPTED: scenario N46 (a HS HID device with a 1,024-byte endpoint) and mutant K94 (D2 A2.3; DELTA2 B6, B8, B9's
     DK_HIDBIG).
N-8  ACCEPTED: --kbd is required, as --demo is; a capture read without it exits 2 (DELTA2 A14; T-READ2 (s); K88 reworded
     to it - draft 1's K88, "the reader ignoring --kbd", rested on option (a) of A2-v and is replaced).
N-9  ACCEPTED: RAT carries one line: comparing the fields with Linux's generic code would need his ruling, if wanted; D2's
     CONTEXT and ALTERNATIVES say the same.
N-10 ACCEPTED: N36's 237 ms runs from the STALL record (#28, t = 1,021) to the port record (#35, t = 1,258) (D2 A2.1;
     DELTA2 B6).
N-11 ACCEPTED, verified: rpi xhci-pci.c:468 sets XHCI_EP_CTX_BROKEN_DCS for the VL805 and xhci-ring.c:678-684 masks the
     hardware dequeue's DCS (blobs 0757c969..., dee30221..., by git hash-object, as INV pins them) [HYP, admitted "VL805
     quirks"]; cited in D2 A2.4 beside B-2.

WHAT IS NOT CHANGED, AND WHY
----------------------------
- The two rules, the TT condition, the bound of four and the DMA budget, which the review found sound.
- Section 8's INVALID rules (C-6's first form chosen; ratified text kept).
- D15's T3 under the text as written (A2-v (c)); his answer to question 3 decides.
- No design for candidate (c): no admitted primary source describes one (the coordinator's instruction, and §6.4).

OPEN POINTS FOR HIM (RAT)
-------------------------
1. Ratify draft 2 with (A2-i)-(A2-iv) and (A2-vii). 2. A2-vi, a HID class request: (a) none, (b) SET_PROTOCOL now.
3. A2-v, what his keyboard statement does to T3: (a), (b) or (c).

New in draft 2 beyond the findings (recorded so the re-review can check them): the rule's name H9r (B-4's re-reading);
the note cconn; the hid record's cc; F5 (FS periodic never completed, a reader-test model only); T-READ2 (o2), (p2), (r),
(s); N43-N48; K91-K99; DELTA2 A24 (E1's pointer to the slot-free enumeration) and A25 (the text for A2-vi (b), applied
only if he chooses it).
