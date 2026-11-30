R0576 - GATE 1 RECORD (specification, ADR amendments, questions, sitting plan) - 2026-11-30
===========================================================================================

Model in force: Sonnet 5.5 (claude-sonnet-5-5), the Gate 0 decision (R0576_USB_Other_Pads.md "Model"). No deviation. No subagent ran. The session read no source outside the repository and the pinned text layers (ref-notes-usb/spectxt: HID 1.11, HUT 1.7). No Circle, Linux or U-Boot; no WinUAE or vAmiga.
Worktree /home/francesco/aminds-build/r0576-gate0-wt, branch r0576-gate0, from head 577e18c2 (Gate 0 with his answers). R0574 read, read-only, from branch r0574-gate0 head 12d771b4 (its specs/usb_mouse_joystick.md revision 3, docs/adr_0090_a4_draft.txt, docs/adr_0093_a1_draft.txt, usb_ptr.c, usb_enum.c, usb_boot.c); nothing there was edited.

1. WHAT WAS WRITTEN (all under releases/R0576_USB_Other_Pads/)
   specs/usb_other_pads.md          the specification, revision 1: 21 sections, statements OP-n.m, each graded; the classifier (two layers), the unit am_hid_select (selection and projection), where it runs (core 3, a scratch map, an 8-slot pool), several pads (OR, deferral, unmount), the
                                    threshold, the wire and the ring, bounds, records and counters, THE RECEIVER [PENDING S3b], the amendments to R0574's text (MJ-7.4, MJ-7.9 (4), MJ-7.12, R-USB-PTR-MULTI and nine more), the K range, tests and mutants, acceptance AT-1..AT-9,
                                    HP1-HP9, the sitting with its expected-outcomes table, the register, Gate 3's order, new architecture and open points. The coordinator renames nothing: the file is already .md.
   docs/adr_0090_a5_draft.txt       ADR-0090 Amendment A5 (the walk joins the K range; the wrapper; PADCLS), in A4's shape; named decisions A5-N1..N6; the Amends table; conventions; consequences; revision log.
   docs/adr_0093_a2_draft.txt       ADR-0093 Amendment A2 (per-pad slots, OR onto one SW_STATE, the pad as state with a deferral, the re-send after a drop); named decisions A2-N1..N5.
   docs/gate1/domande.md            two questions in Italian (Domanda 5, the threshold; Domanda 6, wrapper or edit); docs/gate1/question_check_gate1.txt (29 items).
   docs/gate1/sitting_plan.txt      the Italian run sheet, one boot, the expected outcomes decided beforehand.
   docs/gate1/rdesc_check.py        the exact check for the receiver's descriptors in R0574's S3b log (reassembles `rdesc` records, checks length and byte sum against the `hid` record, predicts the verdict by the rule of OP-4/OP-5);
                                    run with --selftest on four fixtures formatted as log records (the Competition Pro's 123 bytes, HID B.2 mouse, HID D.1 joystick, the probe's two-Report-ID descriptor), and on r0573_s3a_f.log (exit 1: no rdesc records, as expected).
   R0576_USB_Other_Pads.md          status, gates table, model note (new architecture found). Nothing else of the repository is touched: no src/, no include/, no state file, no CLAUDE.md (the coordinator updates them).

2. WHAT WAS RUN (honest list): `gcc` on a four-line program to read sizeof(am_pad_map_t) on this host (48; Gate 0's research said "about 56": corrected in OP-6.6; the program is in the scratchpad, not in the repository); `python3 -I rdesc_check.py --selftest` (OK); greps over the repository, the pinned text layers and (read-only, `grep -a`) the
   logs. Nothing was built, nothing else was run, nothing on the board. The sums of the Competition Pro's 123 bytes (0x1cb7) agree with R0574's Gate 1 record.

3. THE DESIGN CHOICES AND THEIR REASONS (the one-liners are in the report to the coordinator)
   - Layer 1 by the top-level application collection's usage (1:04, 1:05), layer 2 the Pico's structural rule on the unedited walk: his D2 a; HUT 3.5.3.
   - Wrapper, not edit (OP-5.6, Domanda 6): the shared units are the milestone's one copy and the Pico is not reflashed; a NEW pure unit am_hid_select, which no firmware build lists, does the pre-pass and the projection; the walk and the decoder stay byte-identical. The identity property (T-PROJ) makes "the Pi equals the Pico where the Pico is right" a test.
   - The walk joins the K range (R0574's own A4.2 said this would be a list change). Each K rule re-checked against the walk's source (read in full).
   - Report ID: the projection selects ONE candidate and rewrites other reports' Input items as Feature items of the same length (the walk's cursor never moves for them); the glue checks the ID byte before the decoder. Push/Pop: expanded by a shadow stack of 4. A long item, a truncated item, an extended usage, more than 16 usages: a visible refusal.
   - Several pads: one tracker (0x03 at the first, 0x02 at the last), 8 slots, the OR; THE PAD IS STATE (a dirty word, not a discarded report): R0574's argument that the pad "restates its state 8 ms later" is true for the Competition Pro only (its own MJ-8.5 says so); a change-only pad would be lost or stuck.
   - Bounds as conventions with reasons: 1,024 bytes, 4 Push levels, 4 Report IDs, bit 512, 8 pads, dt <= 2,000 us (the worker measures the call's own time around it and logs it).
   - Default images byte-identical behind a SEPARATE option AMINDS_USB_PAD (needs AMINDS_USB_PTR), so that R0574's candidate stays reproducible.

4. FINDINGS OF THIS GATE 1 (new facts, beyond Gate 0)
   F1 the walk skips a LONG item as a 2-byte item (W5): refused visibly. F2 the same Report ID declared twice restarts the cursor (W4). F3 R0574's room-test argument for the pad is the named device's only (above). F4 sizeof(am_pad_map_t) = 48 (G0 said about 56). F5 the pad pool's bound is the tracker's own (AM_HID_MOUNT_SLOTS 8; the ninth is refused by am_hid_mount_add).
   F6 an unmount of a non-last pad must recompute and publish the combined word (a held fire of the pad that left). F7 the extended usage is truncated by the walk to 16 bits and bound to the current page (refused visibly). F8 ADR-0034's "No unit, no constant, no type changes" is worded about the CPI conversion (0034:1108); R0574 applied it to all units by its own choice: the question says "patto" and cites A2.3.

5. OPEN, [PENDING S3b]: the receiver's if1 (177 bytes, sum 0x271d) and if2 (20 bytes, sum 0x6ba): spec section 12, T-RECV, the sitting rows; HP1 (R0574's HP2, read from the same log; a vid 0x0738 record BLOCKS R0576). The check: `python3 -I releases/R0576_USB_Other_Pads/docs/gate1/rdesc_check.py /home/francesco/projects/Aminds/logs/r0574_s3b_f.log`,
   then the predicted verdicts typed into T-RECV and the reader before the image is built. No byte of either descriptor is invented anywhere.

6. TO HIM (docs/gate1/domande.md): Domanda 5 (threshold: a as today, Recommended) and Domanda 6 (wrapper, Recommended, or edit). Everything else is the session's choice in the texts, listed as named decisions (A5-N1..N6, A2-N1..N5) for his ratification with the texts.

7. NEXT: the coordinator asks the two questions (after the question check by a fresh session, the rule of 2026-11-25); R0574's S3b; the blind Gate 2 (reviewer by the coordinator's decision: spec 21); ratification; Gate 3 only after R0574's freeze-merge, with the re-base note.

GATE 2 ATTEMPT 1 APPLIED - 2026-11-30 (addendum; the Gate 1 record above is unchanged)
-------------------------------------------------------------------------------------
The blind review (docs/gate2/blind_review_1.md, Opus 5.5) found no blocker and twelve conditions; all were applied or put to him (docs/gate2/response_1.md). Model for this step: Sonnet 5.5, the drafting session; no subagent ran; nothing was built; nothing ran on the board. What was run (host, scratch or read-only): the reviewer's probe2.c and probe3.c re-run (the same figures: probe2's hat at bit 0 against a true bit 2048 and
x=[0..-1]; probe3's 84.9 / 72.6 / 0.0 us), rdesc_check.py's self-test (OK), a 24-line comparison of the script's walk port with the unedited C walk (identical), grep -a on logs/r0573_s3a_f.log for the `if` and `dev` record grammar. Changes: spec revision 2 (change list at its head), ADR-0090 A5 draft 2, ADR-0093 A2 draft 2, rdesc_check.py, the sitting plan, two questions (docs/gate2/domande.md).
Decisions of the session in this step: C-1 placement in src/hal/rpi4/ (his D6 a, no question); C-3's field bound merged into MULTIPKT (one rule); C-5 deleted; C-11 d INFORMATION, not a raised dump; W8 (a Logical Maximum read negative) found and repaired on the scratch map (new text); N-1 kept with its reason. To him: Domanda 7 (several collections: Recommended a, drive all) and Domanda 8 (a report longer than one packet: Recommended a, refuse visibly).

GATE 2 ATTEMPT 2 APPLIED - 2026-11-30 (addendum; the records above are unchanged)
-------------------------------------------------------------------------------
The narrow blind review (docs/gate2/blind_review_2.md, Opus 5.5) found no blocker and ten conditions (C2-1..C2-10) and seven notes; all were applied or put to him (docs/gate2/response_2.md). Model for this step: Sonnet 5.5, the drafting session; no subagent ran; nothing was built; nothing ran on the board; no file of src/ or include/ changed.
What was run (host): the reviewer's probes A-H through rdesc_check.py before (revision 2) and after (revision 3), decoded by the UNEDITED C walk and decoder rebuilt from the worktree (sha256 7cf62b45..., 666d92b1...): docs/gate2/response_2_probes.txt; the random comparison against the C walk (seeds 576, 1, 2; 9,000 descriptors, 4,776 projections, 0 mismatches; identity 1,958 of 1,958); the port check (34 lines, 0); rdesc_check.py --selftest (OK).
Changes: spec revision 3 (change list at its head), ADR-0090 A5 draft 3, ADR-0093 A2 draft 3, rdesc_check.py revision 3, the sitting plan, the three questions (docs/gate2/domande.md). The four silent misreads (C2-1..C2-4) are each now a visible refusal or the right map, shown on the host.
Decisions of the session in this step: C2-2 by the reviewer's option (a) (every report of the descriptor against the MPS, the table in the caller's scratch); C2-3 by the repair in the projection (am_hid_select_fixmap deleted); C2-5 two classes of refusal and a PADCLS field table; C2-6 a work budget (8 projections per interface) AND the criterion as the sum of dt per interface; C2-9 put to him as Domanda 9 (Recommended: the cross is a hat or two axes). New mechanism that a further reviewer must see: the report-length table, the projector's tracked maximum, the budget counter, the refusal class flag (response_2.md, last section).
NEXT: a narrow re-check of the clauses named in the change list; the fresh-session question check of the reworded domande.md; then the three questions to him, R0574's S3b log, his ratification; Gate 3 only after R0574's freeze-merge.

