# R0576 Gate 2: blind review, attempt 4

Gate 2 attempt 4 (narrow: the Domanda 7 b removal), Opus 5.5, blind

Date: 2026-11-30. Scope: the diff from revision 4 (c8c25191) to HEAD (21cf7ff4) on `specs/usb_other_pads.md`, `docs/adr_0090_a5_draft.txt`, `docs/adr_0093_a2_draft.txt`, `docs/gate1/rdesc_check.py` and `docs/gate1/sitting_plan.txt`, read against `docs/gate2/removal_7b.md`, `docs/gate2/risposte.md` and `docs/gate2/domande.md` at c8c25191. I also read the register rows in `NATIVE_USB_INPUT_MILESTONE_STATE.md` and `docs/gate2/ratifica.txt` where they touch the scope.
Method: I read the spec diff hunk by hunk (git word-diff, 280 changed spans), the two ADR diffs and the script diff in full. I wrote my own probes, which ran in `/home/francesco/aminds-build/r0576-gate2d-scratch/` (`diff45.py`, `targ.py`, `pico.py`; rc4.py and rc5.py there are byte copies of the script at c8c25191 and at HEAD). They use the author's harness, built from the unedited C walk and decoder (`/home/francesco/aminds-build/r0576-7b-scratch/harness`). Nothing was committed or built in any repository, and nothing ran on the board.

## Verdict: PASS WITH CONDITIONS

The removal is clean in mechanism. For the first joystick collection, revision 5 predicts exactly what revision 4 predicted. Fields of later collections never leak into the selected collection's map. The single-slot Report ID check is sound, `extra` is ncoll - 1, and the timing arithmetic is right. Four small text fixes are needed before ratification: one dangling test line, one stale figure in ADR-0090 A5, one line in OP-1.5's "COMPLETE" list, and the `torid` spelling. None needs another blind round; a coordinator check of the four edits is enough.

## (1) Removal-only apart from section C? Is section C complete?

- **Spec.** Every changed span falls into one of these: (a) a removal named in removal_7b.md A/B; (b) recorded answers (the Round 3 paragraph, OP-19, OP-20/21); (c) one of the C items. I found no new mechanism. The `coll` argument, `nx`, OP_WALK_MAX, OP_COLL_MAX, the class flag, the per-collection loop and the chain are all gone from the normative text. They remain only in the OP-6.7 tombstone, in OP-21.3's record of what was removed, and in the historical change lists.
- **ADR-0093 A2.** Items 1 and 3 change from a chain to one slot with a first-byte check; the rest is status and log lines. Pure removal.
- **ADR-0090 A5.** A5.1 items 1 and 4, A5.4 items 1 and 2, A5.5, A5-N3, A5-N4, the register sentence and the questions are consistent with the spec, apart from C4-2 and N4-2.
- **rdesc_check.py.** `coll` is removed from `select`; `jcount == coll` becomes `jcount == 0`; `coll >= jcount` becomes `jcount == 0`; the `iface` flag, OP_COLL_MAX, OP_WALK_MAX and the loop are gone; `extra` becomes `max(0, ncoll - 1)`. For coll = 0 every surviving branch is the old branch: collection 0 was never limited by the budget, because it has at most 4 candidates and the budget was 8. The self-test passes for both rc4 and rc5.
- **Section C is complete as to mechanism.** One omission is on the test side. New self-test cases were added (probe G's reverse with expectations GR, the GS2 case "a shared report between the other collections leaves collection 0 driven", and the `cand=... extra=` line asserts). They appear only in B's one-line rdesc_check row. They test the narrowed rule rather than add mechanism, so this is acceptable (N4-4).

## (2) The section-C items, probed

| C item | finding |
|---|---|
| 1 OP-4.5 replaced; OP-1.1 words | Correct. The text says what his answer says, including the narrowing of D3 a for one interface only. |
| 2 OP-4.6 cause lists kept | Correct and needed: the order of refusals is not deterministic without the two lists. I checked each list against the script's `desc_refuse` and `cref` paths: every MALFORMED cause except Report Size 0 and the shared report is descriptor-wide, and the rest are selected-collection causes. They match. A shorter text would lose the order rule, so keep it. |
| 3 `extra`, px_coll, px_dt_max, reader row; payload byte left 0 | `extra` = ncoll - 1 verified (below). px_dt_max and the "!= px_walk" row are right. The always-0 byte is a sound choice. px_coll on a REFUSED multi-collection interface is ambiguous: see N4-1. The reader-row change was not carried into T-READER: see C4-1. |
| 4 TOORID's reason | Correct. 4 candidates means 4 projections and 4 walks per call; the bound is unchanged. It matches Domanda 10 b's sentence "se rispondi 7 b serve anche a tenere sotto i 2 millisecondi". |
| 5 OP-10.2 / OP-10.3 recomputed | Arithmetic checked. 1,024 + 4 x 1,024 + 4 x 1,024 = 9,216 item-bytes, at 20 instructions a byte = 184,320. 2,048 field iterations x 60 = 122,880. The table costs about 2,000. Total about 0.31 million instructions, which is 0.206 ms at 1.5 GHz. The range 0.2-0.6 ms holds (about 2.8 times). Per candidate, 0.31 M / 4 = 77,000 instructions, 0.05-0.14 ms. The correction of revision 4's "a quarter" is right: 0.6 ms is under a third of 2,000 us, not a quarter. 0.2-0.6 ms / 76 us = 3-8 polls. The host figures (5.74 us for 4 walks, 2.45 us for a pass, 951 bytes) reproduce from p_time_7b's record. The criterion of 2,000 us is unchanged. The same stale figure survives in ADR-0090 A5's Conventions table: see C4-2. |
| 6 `coll` argument removed | Gone from am_hid_select, am_hid_select_project and usbh_ptr_pad_walk in the spec and ADR A5.4, and from the script. No caller is left. It is still a removal. |
| 7 OP-1.5 "COMPLETE" without a new line | **Not sufficient**: see C4-3, with a probe showing a refusal that is on no list. |
| 8 52-byte slot | Correct. 48 + 1 + 1 = 50 bytes, padded to 52 with or without `nx`. |
| 9 TOORID/POOLFULL rows; `torid` | The rows are right. On the spelling, see C4-4. |
| 10 later collections no longer judged | Correct and intended; this is what the removal means. |

**My probes (diff45.py, seeds 4, 5 and 6, 6,000 descriptors each, 18,000 in all).** The generator built 1 to 8 top-level collections each: joystick, gamepad, mouse or keyboard. It mixed IDs (distinct, shared, and none), nested collections, Push/Pop, hat and button blocks, and MPS values of 8, 16 and 64. About 3,600 per seed had ncoll > 1, and in about 3,300 per seed revision 4 wrote more than one record. Results:
- rev5 `predict()[0]` equals rev4 `predict()[0]` on coll, verdict, app, rid, ncand, plen, f, ncoll and the full map: **18,000/18,000**.
- The PADCLS line equals revision 4's line for collection 0 with only `extra` changed to ncoll - 1: **18,000/18,000**.
- The unedited C walk on revision 5's winning projection equals the script's map: **4,321/4,321 DRIVEN**.
- Metamorphic test, "collections 1+ never mix in": I kept every byte up to and including the first joystick collection and regenerated the later collections, keeping their IDs. Whenever neither run was a descriptor-wide or shared-report refusal (which legitimately depend on the others), verdict, rid, cand, plen, f and map stayed identical: **8,022/8,022**.

**Targeted cases (targ.py).** An EXTUSAGE or TOORID fault in collection 1 leaves collection 0 DRIVEN with extra=1; under revision 4 these wrote a second, refused record. A report of collection 1 longer than the MPS gives MULTIPKT for the whole interface, rid=2, coll=0/2. A mouse (ID 1) followed by a joystick (ID 2) gives the joystick, coll=0/1. Nine joysticks give coll=0/9 extra=8 and drive ID 1. Collection 1 without its own `85` inherits ID 1 (the global persists), which is a shared report and gives MALFORMED. All of these follow HID and OP-4.6.

**Single-slot Report ID check (OP-7.3 (d), A2.1 item 3).** A slot with report_id 0 can exist only when the descriptor has no Report ID item. Any Input in another top-level collection then shares report 0, which is MALFORMED (OP-5.2). So "owns every report" is safe. With IDs, the other collections' reports differ in their first byte and are counted in px_rid. T-PADGLUE pins this: "a report of ID 2 counted px_rid".

## (3) What the removal left dangling

- **C4-1.** OP-15.1 T-READER still ends with "PADCLS count = px_walk + px_coll". OP-11.5 now says "the PADCLS records != px_walk" is a FAIL. With the reader built to T-READER's line, a healthy log that contains an adapter interface (px_coll = 1, one record) would FAIL. removal_7b.md B lists OP-15.1 only for T-SEL and T-PADGLUE.
- **C4-2.** ADR-0090 A5's Conventions table, row "the dt criterion", still says "above the top of the range for the worst interface (1.4 ms)". A5.4 item 2 and SPEC OP-10.2 say the worst call is 0.2-0.6 ms. The ratified table would carry revision 4's figure.
- These are fine: the OP-6.7 tombstone and OP-21.3's [Q7 b] record (history, labelled "REMOVED (applied)"); OP-15.3's note on TIME-D and TIME-E; OP-15.4's history sentence; the sitting plan line (dt of the record); OP-18.3, AT-8, AT-9 and HP4. OP-18.4 has no FP that names the chain or the budget. The mutant list has no chain or budget mutant left, and "the first collection taken instead of the first joystick one" still pins the selection. The register rows in the milestone state match OP-19.
- N4-3 covers leftover vocabulary in the script.

## (4) His answers D1-D10

- **D1 b, D2 a, D4 a, D5 a and D6 a:** unchanged. No `src/` or `include/` change; the walk and decoder are not edited.
- **D3 a:** narrowed only for several joysticks in ONE interface (OP-4.5, R-USB-PAD-MULTICOLL), exactly as Domanda 7 b said. Separate cables and one interface per joystick are still OR-summed (OP-7.4).
- **D7 b:** every promise of the option is kept. The chain is gone, as are dispatch by number, a record per joystick, the two classes, the budget and their test cases. The time is 0.2-0.6 ms, and "il log lo dice, nel campo extra" holds (extra = ncoll - 1).
- **D8 a, D9 a and D10 a:** unchanged text plus registers. The bound behind D10's "toorid" is still 4.
- **One gap**, not in what he was told but in what he will ratify: OP-1.5's "COMPLETE" claim (C4-3).

## (5) `torid` versus `toorid`

He was shown: un joystick che dichiara piu' di 4 numeri di rapporto (verdetto "toorid"). Today the texts use three spellings:
- verdict TOORID (OP-4.6, OP-1.5 (A)(7), ADR A5) and register R-USB-PAD-TOORID;
- `torid` in the printer list (OP-11.1), px_refused_other's sum (OP-11.2), the script's VERDICT_NAMES, cref and self-test, and the milestone row ("verdict `torid` in the log");
- `TORID` in OP-12.2's verdict table.

**A fix is needed. Rename rather than add a dated note** (C4-4). Nothing is built, so the rename costs nothing. It makes the log word match the verdict name, the register row and the word he saw, so he finds `toorid` when he searches a log for it. A dated note would keep three spellings for good. ratifica.txt's parenthetical ("verdetto nel log: 'torid'; la domanda lo scriveva 'toorid'") then becomes unnecessary. The sheet has not yet been put to him, so the change is free.

## Conditions

**C4-1 (dangling reader test).** In OP-15.1 T-READER, change "PADCLS count = px_walk + px_coll" to "PADCLS count = px_walk", and add that line to removal_7b.md B. Evidence: spec line 479 against OP-11.5 (line 381), which reads "the PADCLS records != px_walk".

**C4-2 (stale figure in ADR-0090 A5).** In the Conventions table, row "the dt criterion": change "above the top of the range for the worst interface (1.4 ms)" to "above the top of the range for the worst call (0.6 ms)". Evidence: adr_0090_a5_draft.txt:116 against :63 and SPEC OP-10.2.

**C4-3 (OP-1.5 is no longer complete).** Removing (B)'s last item left one Pi/Pico difference that no list names. pico.py shows it:
- **The descriptor.** Collection 0 is a gamepad (ID 1) with a hat and no buttons. Collection 1 is a gamepad (ID 2) with a hat and two buttons.
- **The Pico.** The bare C walk gives `ok=1 rid=2 hat@0 b0@4 b1@5`. Reports of BOTH IDs decode as the pad: `02 10` and `01 10` both give sw=0x11. The Pico drives a mixed map.
- **Revision 4** drove collection 1.
- **Revision 5** says `coll=0/2 verdict=struct ... extra=1`.

So the Pi now refuses STRUCT where the Pico drives. STRUCT is not in (A), and (B)'s "several Report IDs" covers a misread that the Pi reads right, not a refusal.
- **Fix, one line and no mechanism.** In OP-1.5, add to (A) or as a new (B) item: "several joystick collections in one interface: the Pi selects the first and counts the others (OP-4.5, R-USB-PAD-MULTICOLL); the Pico walks them as one mixed map, so it may drive (misread) a descriptor whose first joystick collection alone the Pi refuses (STRUCT, or the first collection's own refusal)".
- **Also** mirror it in ADR-0090 A5-N6's (A) list, and record it in removal_7b.md C7 as the one line added.

**C4-4 (`torid` to `toorid`).** Rename the log word to `toorid`:
- in the spec: OP-11.1's printer names, OP-11.2's px_refused_other sum, and OP-12.2's table (TORID to TOORID);
- in rdesc_check.py: VERDICT_NAMES, the `cref` literal and the self-test assert;
- in NATIVE_USB_INPUT_MILESTONE_STATE.md: the R-USB-PAD-TOORID row ("verdict `toorid`");
- in ratifica.txt: drop the parenthetical, and record the rename in question_check_ratifica.txt.

Then re-run the self-test. Probe records already written stay as history.

## Notes

**N4-1 (px_coll when the interface is refused).** OP-11.2 says "joystick collections NOT driven: ncoll - 1 of each interface that has several". For an interface refused as a whole after a completed scan (for example MULTIPKT, coll=0/2), every collection is undriven, but the record prints extra=1. Suggest defining px_coll as "the sum of the records' `extra`", so it is exactly ncoll - 1, or 0 for a 0/0 record. That pins the counter to the record. If wanted, it also gives the reader an identity for free (px_coll == the sum of `extra` over PADCLS records) to replace the removed "px_walk + px_coll" row. This is optional and adds no mechanism.

**N4-2 (ADR-0090 A5).** A5-N7 still phrases Domande 8, 9 and 10 as open choices ("refused visibly, Recommended, or reassembled ..."), although only Domanda 7 is updated to "his Domanda 7 b". Reword as "answered 8 a, 9 a, 10 a". The register sentence (line 127) lists R-USB-PAD-DPAD twice and MULTIPKT without "his Domanda 8 a". This is cosmetic.

**N4-3 (script leftovers).** rdesc_check.py comments still say "(collection-level)" (line 306) and "descriptor-level" (lines 598, 701, 750), the names of the removed classes. Reword when C4-4 touches the file. No behaviour is involved.

**N4-4 (removal_7b.md C).** It is complete for mechanism. For the record it could list the self-test cases that are new rather than rewritten: GR (probe G reversed), GS2, and the `cand=/extra=` line asserts. The spec's "1-2.8 times" against revision 4's "1-2.7" is rounding (0.6 / 0.206 is about 2.9) and needs no change.

Ratifiable once C4-1..C4-4 are applied. The coordinator can check the four edits; no further blind round is needed.
