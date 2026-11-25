R0568 - ADR-0090 AMENDMENT A2: RESPONSE TO THE NARROW BLIND GATE 2, ATTEMPT 2 (docs/gate4/a2_blind_review_2.md, d6ac8d6f)
=========================================================================================================================

Date: 2026-11-25. By the gate-new-mechanism-implementation subagent (Opus 5.5, claude-opus-5-5), on r0568-gate0 at
d6ac8d6f. Texts only; nothing built or run. Every finding is disposed by id and applied in draft 3 ("D3" =
docs/adr_0090_a2_draft.txt; "DELTA3" = specs/usb_host_rev6_delta.txt; "SHEET" = docs/gate4/sitting_plan_s2b.txt, bozza 3;
"RAT" = docs/gate4/ratifica_a2.txt). The code sites C-1 names were re-read at the worktree (usb_enum.c:304-326, :466-494,
:505-560); HID 1.11 §7.2.4 (PDF p.63, "infinity for joysticks and mice") and §7.2.6 (PDF p.64, "This request is supported
by devices in the boot subclass") were re-read for C-4 and C-5.

CONDITIONS
----------
C-1  ACCEPTED. The slot-free J_ENUM is queued only when the freed slot's removal is rule 1's (H9r, reason detach set by
     rule 1); an abandon's, a parent's or a disconnect's removal queues nothing, so an abandoned device's port is left as
     it is until its next connection change (T6, the ratified meaning). D3 A2.1 ("ONLY RULE 1's REMOVAL", with the
     abandon path the review traced); DELTA3 A9; scenario N49 (an abandoned FS device on a hub port: one gone
     reason=abandon, no second enumeration until a connection change), mutant K100 (the J_ENUM for every removal). A2-vi
     (b)'s scenario and mutant, draft 2's N49 and K100, are renumbered N50 and K101 (DELTA3 A25).
C-2  ACCEPTED. F5's one consumer is named, T-READ2 (p3): F5's transcript, both FS witnesses at EP State 1 with n = 0, no
     cc 36, the mouse delivering -> H34 NOT SEPARABLE (under C-4's form), H35 "no TD completed". F5 is stated to produce
     only T-READ2 inputs: never a T-ENUM golden, never a mutant's killer (D3 A2.8; DELTA3 A15, B7, B9). (p) is stated to be
     a hand-made capture, which F5 cannot produce.
C-3  ACCEPTED. T-READ2 (q) on S2's own records now expects H34 NOT SEPARABLE with INFO "revision 5 capture": W1 is not
     reached (the joystick's cc 36 was followed about 147 ms later by its port's change, #34 t = 1,111 -> #35 t = 1,258) and
     W2 needs epst records, which a revision-5 capture has none of (DELTA3 A15). D3's CONTEXT keeps its [INF] "evidence
     against".
C-4  ACCEPTED, the FIRST option, the coordinating session's choice (no new question for him, the fewest board rows): H34
     is REFUTED only from the cc 36 branch (W1's cc 36 at least twice, each with no connection change on its port within
     the following second, AND W2's pipes at EP State 1 with n = 0 in two successive snapshots, the mouse counting > 0);
     the joystick's pipe at EP State 1 with n = 0 and no cc 36 reads NOT SEPARABLE, because HID 1.11 §7.2.4 (PDF p.63)
     recommends "infinity for joysticks and mice" as the default idle rate, so an unmoved, correctly enumerated joystick
     legitimately sends nothing and the reader cannot see whether he moved it; "both at zero" pointing to (c) is graded
     [INF]. The choice and its reason are recorded in D3 A2.7 H34 as THE COORDINATING SESSION'S CHOICE, with its cost (an
     FS fault showing only as silence on the joystick reads NOT SEPARABLE, not REFUTED). DELTA3 A14; SHEET's H34 text and
     its outcome-table row (the sheet already asks him to move the joystick after the replug, now with the reason); RAT's
     point 5.
C-5  ACCEPTED. A2.6 (b) and DELTA3 A25 state that the mouse (3/1/2, boot subclass) IS included, with the reason: §7.2.6
     says the request "is supported by devices in the boot subclass" and that the host "should set the desired protocol
     whenever initializing a device", making no distinction between keyboards and mice. Its cost is added to (b) in D3
     and in RAT's question 2: the request reaches the mouse, the only device that delivered at S2, so a mouse answering
     it badly could fail S2b on a device that passed [HYP].

NOTES
-----
N-1  ACCEPTED: D3 A2.4's epst example in 7.2's order, deq last.
N-2  ACCEPTED: A2-vii's cost restated: only a replug inside one 256 ms hub status period reaches the dropped list; a
     slower replug by hand reads as a disconnect (H10), not rule 1 (D3 A2.1, dated note).
N-3  ACCEPTED: H32's two REFUTED branches are exclusive by one 10 s window from the request ("late drop" a rule-1 detach
     within it; "genuine STALL" no connection change within it); a change after 10 s is read by H33, not H32 (D3 A2.7;
     DELTA3 A14; SHEET).
N-4  ACCEPTED: H33 is retitled "... AND RULE 1 ACTS ON IT"; D3 says S2b's check reads the rule's effect, and that the
     device left and came back rests on §11.24.2.7.2.1, §11.24.2.7.1.2 and PORT_ENABLE 0, not on S2b.
N-5  ACCEPTED: F.3's opening sentence, "In order to be a USB Boot Keyboard, a keyboard should meet the following
     requirements", quoted beside its "shall" in D3's CONTEXT.
N-6  ACCEPTED: DELTA3 A3: the late drop's "rd=stall seen" bit belongs to the slot.
N-7  ACCEPTED: RAT's question 3 opens with the fact: under F.3 the receiver's first interface should report whatever the
     keyboard is doing, so his statement serves mainly to read the causes of a silence.
N-8  ACCEPTED: D3 A2.4's worst case adds the boot's global and hub records (9 at S2, #1-#9; about 11 at most): about
     187 < 256.

RAT, RE-READ AS HE WILL SEE IT (the coordinator's step 3)
---------------------------------------------------------
Shortened: the S2 summary to five lines, the changes to five points in plain words, the session's choices one line each;
three questions, each option with its reason or benefit and its cost; no option marked recommended, and where the text is
written with one option the sheet says so and why. F.3 and F.4 stay in question 2 (attempt 1's C-5), F.3's fact opens
question 3 (N-7), the mouse's cost is in question 2's (b) (C-5), the joystick's drop is "dedotta, non osservata", and the
FS suspicion is "una deduzione".

Not changed: the INVALID rules, D15's T3 under A2-v (c), the two rules, the bound, the DMA budget.
