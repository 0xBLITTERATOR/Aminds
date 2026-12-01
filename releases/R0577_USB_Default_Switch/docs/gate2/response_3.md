# R0577: Gate 2 narrow re-review 3, dispositions (revision 2b, text fixes only), 2026-12-01

Review: `docs/gate2/blind_review_3.md` (Opus 5.5, blind, narrow): PASS WITH CONDITIONS, no blocker. It has six conditions (here C3-1..C3-6) and eight notes (N3-1..N3-8), and says no further blind round is needed. None needs the owner's decision.
Model: Opus 5.5 (claude-opus-5-5), the Gate 2 author. No subagent ran. No deviation.

Names used below:
- SPEC = `specs/usb_default_switch.md` revision 2b. It is still revision 2; its "REVISION 2b: CHANGE LIST" is at the head, and each changed clause carries "(2b, C3-n)" or "(2b, N3-n)".
- A6 = `docs/adr_0090_a6_draft.txt` draft 2b.
- A2 = `docs/adr_0091_a2_draft.txt` draft 2b.
- PLAN = `docs/gate1/sitting_plan.txt` revision 2b.

Every claim was checked by a code or reader read, or a grep, before it was applied. Nothing was built and nothing was re-run beyond greps. `response_1.md` and `response_2.md` are not edited.

## Disposition table

| # | verdict | what I verified | where applied |
|---|---|---|---|
| C3-1 | ACCEPTED | `grep "last mount line"` found the four places (MD-R2, DS-11.2 (8), DS-11.4 (a), 19.2 (5)) and revision 2's change list. | SPEC DS-8.9 (MD-R2), DS-11.2 (8), DS-11.4 (a), 19.2 (5): "the latest of the three mount lines' first occurrences (DS-5.12)". Revision 2's change-list line is marked, not rewritten. |
| C3-2 | ACCEPTED | This follows from DS-5.11's own facts: the pad reports about 122 a second through Q (60-90 s) and through the several minutes after it, and the boot is one sample. A rare per-transfer or per-access perturbation is more likely to first diverge after the first user event. 2a's "the pad's was already present in Q" was an inference I drew from a presence fact; it did not follow. | SPEC DS-5.11 (a clean Q rules out only what diverges within Q; the three unseparated causes), DS-5.12's last paragraph, DS-5.13 (AFTER-INPUT's three causes), HP4; A6.6 (F); PLAN's AFTER-INPUT row. "Neither FAIL row clears core 3" and the verdicts are unchanged. |
| C3-3 | ACCEPTED | `adr_0090_a6_draft.txt:35` still read "R0569's image is ..."; ADR-0091 A2.3, which it cites, says the opposite. | A6.1 item 3; A6's draft-2a header (it now says 2a missed A6.1), the draft-2b header, the revision log. This also records that `response_2.md`'s C2-3 row missed this line. |
| C3-4 | ACCEPTED | `read_s3b.py:426` is `verdict("INVALID", "WRONG-DISKETTE", "the banner's disk=...")` on the head path, and `:730` is the swap block's load-line form. `read_s4.py:408` lists WRONG-DISKETTE among its EARLY rows. | SPEC DS-11.5: REMOVED "R0574's menu-load WRONG-DISKETTE (read_s3b.py:730)"; KEPT "R0574's power-on WRONG-DISKETTE (read_s3b.py:426) with R0572's (:67, :85, :92, :96), one instance printed". T-READ3's row for the name is the kept power-on injection. |
| C3-5 | ACCEPTED | The case reads as the review says: a wrong Up/Down choice on a healthy board leaves the step's own line absent, which under 2a was FAIL MENU-NO-CHOICE, and FAIL precedes INVALID (DS-10.7). | SPEC DS-10.9's row (count-based per drive: DF0 3, DF1 1; fewer requests is FAIL, a wrong name with the count met is INVALID WRONG-DISKETTE), DS-11.4 (e) (the injection: step b naming his Workbench reads INVALID, two DF0 requests read FAIL); PLAN's row. |
| C3-6 | ACCEPTED | A bump ends Q only if the sensor registers it, and the boot is INVALID only if the quiet length then falls below 2,500 fields (DS-5.13 (ii)). | SPEC DS-10.5; PLAN boot 2 step a ("SE URTI IL TAVOLO, NON FERMARTI: continua il foglio fino in fondo e dimmelo con le risposte. Se il mouse si e' mosso troppo presto, il lettore lo vede e l'avvio NON VALE (si ripete una volta); se no, non cambia niente."). |
| N3-1 | PARTLY ACCEPTED | The bridge's gap rule (`am_input_bridge.c:90-99`, release_all then clear_pointing) is already FAIL IP4 by kbd_seq_gaps (`read_s3b.py:201`). The port's recovery after a refused push (`am_input_port.c:47-51`, TAKE_BTN) is NOT a FAIL today: no reader reads `in_refused` (a grep of `read_s3b.py` and `read_s4.py` finds it nowhere), though the status line carries it (109 lines of R0572's c2b). | SPEC DS-5.12: both paths named. MOUNT-RECORD's FAIL text prints kbd_seq_gaps and in_refused of the last status line, so a corrective release sees which path put the `mouse btn 0` first. No new FAIL row. |
| N3-2 | NOTED | S2 is not cited for the mount order. | - |
| N3-3 | ACCEPTED | `read_s3b.py:676-680`: a11 "no" makes INVALID MOUSE-NOT-MOVED. `:689-695`: it also denies "mouse", which suppresses PTR-NO-REPORT (`:484-485`). `:780-797`: `inval` is returned before the answer FAILs. | SPEC DS-11.5: a11 is "no" only on his declared skip of step c; h6 is never fed to a11. A broken mouse with h6 "no" reads FAIL. The precedence: a log FAIL; then h6 "no" as FAIL; INVALID MOUSE-NOT-MOVED only by the declared skip. |
| N3-4 | ACCEPTED, by splitting h7 | a12 "no" denies "pad_moved", which suppresses PAD-NO-CHANGE (`read_s3b.py:497`, `:689-695`). | SPEC DS-10.6: h7 "you moved the joystick in the four directions and pressed fire three times" and h8 "after the joystick you waited at least two minutes untouched before power off", both positive, each "no" INVALID. DS-11.5: a12 is "no" only on h7 "no" or a declared skip of step d; h8 never feeds a12. DS-11.2 (5). PLAN h7, h8. |
| N3-5 | ACCEPTED | - | SPEC section 2 (d), 18 row 5b: the source says only "-DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF is the UART image without the drives (ADR-0091 A2.3)" and, at :361, "OFF = the image without the drives (with -DAMINDS_USB_HOST=OFF, the UART one: ADR-0091 A2.3)". A2.3 keeps the identity claim and says which base it means (main 68bfb0a5, or the Gate 3 rebase named in R0577's gate3_record). |
| N3-6 | ACCEPTED | A2's 2a header named "A2.2's comment"; `git diff` shows A2.2 untouched in 2a. | A2 headers (2a corrected, 2b added), CONSEQUENCES ("a reader who needs R0569's image uses the delivered file"; R0577's rollback is kernel8-r0575-shipped, then kernel8-r0572-shipped), revision log. |
| N3-7 | ACCEPTED | - | SPEC DS-10.6; PLAN h2 "almeno un minuto". |
| N3-8 | NOTED | - | - |

## Positive form and steps
The two questions that changed or were added in 2b keep the positive form, and every step stays mandatory:
- h2: "dopo che la Shell e' comparsa hai aspettato almeno un minuto senza toccare niente";
- h8: "dopo il joystick hai aspettato almeno due minuti senza toccare niente prima di spegnere".

The reader lessons carried since revision 2 are unchanged: ratio=, the drain wait, the cut last line, TORN-DENSE, and FAIL before INVALID.

## To the coordinator
No question for the owner. The reviewer judged that no further blind round is needed; the clauses of "REVISION 2b: CHANGE LIST" are what a coordinator check would read.
