# R0576: the removal of his Domanda 7 b, clause by clause (for a narrow reviewer), 2026-11-30

His answer (verbatim, `docs/gate2/risposte.md`): "b: guido solo il primo joystick dell'adattatore, gli altri sono contati e annotati (R-USB-PAD-MULTICOLL) (Recommended)".
Applied as OP-21.3 [Q7 b] listed it: ONE removal of mechanism, no mechanism added. Texts: `specs/usb_other_pads.md` revision 5 (was 4, c8c25191), `docs/adr_0090_a5_draft.txt` draft 5, `docs/adr_0093_a2_draft.txt` draft 5, `docs/gate1/rdesc_check.py` revision 5, one line of `docs/gate1/sitting_plan.txt`. `src/` and `include/` untouched, nothing built, nothing on the board.
How to check: `git diff c8c25191 -- releases/R0576_USB_Other_Pads/specs/usb_other_pads.md` (47 hunks) and this list; the probes before and after are `docs/gate2/response_7b_probes.txt`.
Model: Sonnet 5.5, the drafting session; no subagent ran.

## A. What the question's list asked for, and where it went (OP-21.3 [Q7 b] (1)-(7))

| OP-21.3 item | what left | where in revision 5 |
|---|---|---|
| (1) the chain, the dispatch, the ninth-collection rule | the `nx` field and the chain of slots (OP-6.4); the whole of OP-6.7 (a one-line tombstone stays); the dispatch over a chain (OP-7.3 (d)); "the whole chain is freed" (OP-6.4, OP-7.2, OP-7.6); `(f)` "every slot of every mounted pad" is "every mounted pad"; the rule "a ninth collection is counted in `extra`" | OP-6.4, OP-6.7, OP-7.1, OP-7.2, OP-7.3 (d) (f), OP-7.6; ADR-0093 A2.1 items 1 and 3 |
| (2) the loop of calls | the loop `for coll = 0, 1, ...`, its stop rule, the interface's count of projections carried across calls, the copy of the source "kept for the later collections", the `coll` argument | OP-6.2 (one call, the first joystick collection), OP-5.1, OP-5.3, section 2 (usb_enum.c row); ADR-0090 A5.4 item 1 |
| (3) per-collection records; the two refusal classes | one record per collection; the class flag in am_hid_sel_t; the loop's stop rule; the table's class column and "(DESCRIPTOR-level: one record, the loop stops)" | OP-11.1 (one record per interface, `coll=0/N`), OP-4.6, OP-5.1, OP-5.2; ADR-0090 A5.1 item 4, A5.5, A5-N3 |
| (4) the per-interface work budget | OP_WALK_MAX = 8 and OP_COLL_MAX = 8; "LONG for a spent budget"; the 0.75 million / 0.5-1.4 ms estimate (replaced by the per-call one, below) | OP-4.6 (LONG), OP-5.4, OP-10.2, OP-10.3, OP-20.3; ADR-0090 A5.4 item 2, A5-N4, the Conventions table |
| (5) tests, mutants | T-PADGLUE's chain cases (a pad of two collections: dispatch, chain freed at unmount/disarm/DEAD, a collection POOLFULL after one driven); the mutants "the chain's dispatch taking the first slot whatever the ID" and "the chain not freed at unmount"; TIME-D and TIME-E; the budget mutants (per collection, off by one) and probe H as a budget case; the mutant "a descriptor-level refusal that does not end the loop, or a collection-level one that does"; the mutant "px_dt_max kept per record" (its reason, the SUM, is gone); T-SEL's "two collections both driven" | OP-15.1, OP-15.2, OP-15.3 |
| (6) register | R-USB-PAD-MULTICOLL opened; R-USB-PAD-LONG loses "a collection beyond the interface's eight projections"; OP-1.5 (B)'s last item and (A)(8)'s third clause | OP-19, OP-1.5 |
| (7) the pool | nothing to remove in text beyond the consequences: an 8-joystick adapter no longer fills the pool of 8; "which joystick of an adapter takes the slots" no longer depends on the enumeration order | (follows from (1)-(2); no clause carried it) |

What the question said STAYS, and does: pass 1 scanning to the end (OP-5.2: every report's length, the ID rule), the shared-report MALFORMED, the length table and its clear (C3-2), the W8 repair, the clauses of Domande 8, 9 and 10.

## B. Every clause touched, in file order

| clause | change |
|---|---|
| head: Status, Round 3 paragraph | status line says revision 5; Round 3 says the four answers (7 b, 8 a, 9 a, 10 a), the [Q7 b] marker is gone from the places list |
| REVISION 5: CHANGE LIST | new (a list, no mechanism); C2-5 and C2-6 of revision 3's list carry a note "[REMOVED at revision 5]" |
| OP-1.1 | "(the FIRST such collection of the interface, OP-4.5)" |
| OP-1.5 (A)(8) | the third clause (a ninth projection) removed |
| OP-1.5 (B) | the last item (several joystick collections, OP-6.7) removed |
| section 2, usb_enum.c row | "a loop of calls ... one per joystick collection" -> "ONE call" |
| OP-4.1 | "EVERY such collection is selected (OP-6.7; [Q7 b] only the first)" -> the first is the selected one, the others only counted |
| OP-4.5 | replaced by revision 1's rule with his answer (see C 1) |
| OP-4.6 | "per walked collection" -> "per walked interface"; LONG without the spent budget; the two classes' names removed, the two cause lists kept (see C 2); pass 1's "stops at a descriptor-level syntax refusal" -> "at a syntax refusal of the descriptor"; order items (1), (2), (4) reworded without class names and without "or the budget" |
| OP-5.1 | `coll` removed from am_hid_select and am_hid_select_project; "the coll-th" -> "the FIRST"; the CLASS field of am_hid_sel_t removed |
| OP-5.2 | "once per joystick collection" -> "once per interface"; "the coll-th" -> "the first"; "(C2-5: the classes ...)" -> "the causes"; TOORID's reason (see C 4); "descriptor-level" words dropped in three places (the r = 0 rule, the multipacket verdict, the shared-report line) with no change of rule; C3-2's example "call k >= 1" -> "the call for the next interface" |
| OP-5.3 | "of collection coll" -> "of the selected collection"; "collection-level," dropped |
| OP-5.4 | the budget branch removed |
| OP-6.2 | one call; the copy kept "for the later collections" removed; "chain the slot" -> "set pm"; info struct without the collection index; one record, one counter set (see C 3) |
| OP-6.4 | `nx` and the chain removed; "frees the whole chain" -> "the slot" |
| OP-6.5 | "across candidates, collections and interfaces" -> "candidates and interfaces"; "the calls of one interface" -> "the call" |
| OP-6.7 | removed whole; a one-line tombstone |
| OP-7.1, OP-7.2, OP-7.3 (d) (f), OP-7.6 | "a pipe several driven collections", "whole chain", dispatch over a chain, "every slot of every mounted pad", "whole chain cleared" removed |
| OP-10.2 | rewritten for one call (see C 5) |
| OP-10.3 | OP_WALK_MAX and OP_COLL_MAX removed; OP_RID_MAX's figures recomputed (see C 5) |
| OP-11.1 | one record per interface; the table without its class column, `k/N` -> `0/N`; `extra` = max(0, ncoll - 1); the last sentence on the counters' verdict removed |
| OP-11.2 | px_drv, px_refused_other, px_full without "collection 0"; px_coll and px_dt_max redefined (see C 3) |
| OP-11.4 | IPX1 "for its collection 0" removed |
| OP-11.5 | "PADCLS records != px_walk + px_coll" -> "!= px_walk"; "the SUM of dt over the records of one interface" -> "the dt of a record" |
| OP-12.2 step (3) | "the budget ... the two classes ..., each collection in turn" -> "in the order of OP-4.6, for the first joystick collection" |
| OP-15.1 (T-SEL, T-PADGLUE), OP-15.2, OP-15.3, OP-15.4 | cases and mutants of A (5); OP-15.4 gains one sentence about revision 5 |
| AT-8, AT-9, HP4, OP-18.1, OP-18.3 | "SUM of dt" -> "dt of the record"; "and the chain" removed from the DRIVEN branch lists |
| OP-19 (register) | MULTICOLL, MULTIPKT, DPAD, LONG updated with his answers; TOORID and POOLFULL added (Domanda 10 a) |
| OP-20.1, OP-20.3, OP-21.2, OP-21.3, [Q10 b] | his answers recorded; TIME-D/E and the 0.75 million removed from the readings owed; OP-21.3's [Q7 b] list kept as the record, "REMOVED (applied)"; [Q10 b] "per collection" -> "per call" |
| ADR-0090 A5 draft 5 | A5.1 items 1 and 4; A5.4 items 1 and 2; A5.5; A5-N3, A5-N4, A5-N7; the Conventions table (the OP_WALK_MAX row removed, the dt criterion); the register sentence; the questions; a revision-log line |
| ADR-0093 A2 draft 5 | A2.1 items 1 and 3; the status and the questions; a revision-log line |
| rdesc_check.py revision 5 | `coll` removed from select; OP_COLL_MAX, OP_WALK_MAX and the `iface` flag removed; predict gives ONE record; `extra` = ncoll - 1; the self-test cases of the several-collection behaviour changed (probe G both ways, the shared report, probe H's shape, TWOCOLL, C3-2) |
| sitting_plan.txt | "la somma dei campi dt delle righe padcls" -> "il campo dt della riga padcls" |

## C. WHAT IS NOT A PURE REMOVAL (a reviewer must see these)

1. OP-4.5 is REPLACED, not deleted: the text of revision 1's OP-4.5 (reviewed at attempt 1) with his answer and the sentence that it narrows D3 a (the question said so). OP-1.1 gained "(the FIRST such collection of the interface, OP-4.5)": words that state the narrowing, no mechanism.
2. OP-4.6: the two refusal classes lose their names, but the ORDER of the refusals needs both cause lists (a fault of the descriptor as a whole outranks a fault of the selected collection found earlier). The lists are kept as "in the descriptor as a whole" and "in the selected collection". I judged this the minimum that keeps the verdict deterministic and equal to the script's; the reviewer decides whether a shorter text suffices.
3. Counters and the record, redefined because their old meaning was per record of a later collection: `extra` = ncoll - 1 (was max(0, ncoll - 8)); px_coll = the joystick collections NOT driven (was the PADCLS records of later collections); px_dt_max = the largest dt (was the largest SUM); the reader row "PADCLS records != px_walk + px_coll" is "!= px_walk". The record's payload word c keeps its "collection index << 24" byte, which is always 0 now: LEFT IN PLACE on purpose (no layout change in a record nothing has been built for); the printer prints `coll=0/N` as OP-21.3 (3) says.
4. TOORID's reason: N3-4 (revision 4) had said the time reason for "at most 4 candidates" was gone under the budget and only the array remained. Without the budget the time reason is back (4 projections, 4 walks a call). The sentence says so; the bound is unchanged (4).
5. OP-10.2 and OP-10.3 recomputed (a consequence, the numbers are the same method and constants): 9,216 item-bytes, 2,048 field iterations, about 0.3 million instructions, plausible range 0.2-0.6 ms [INF]; OP_RID_MAX's per-candidate figure 94,000 -> 77,000 instructions and the range 0.05-0.14 ms; I also corrected an arithmetic claim of revision 4's ("the 4 candidates stay inside a quarter of the 2,000 us criterion": 4 x 0.17 ms is 0.68 ms, above a quarter): revision 5 says 0.6 ms, under a third. The 2,000 us criterion itself is unchanged.
6. API: the `coll` argument is removed from am_hid_select, am_hid_select_project and usbh_ptr_pad_walk (a constant 0 would be dead). OP-21.3 listed "ONE call, for collection 0", not the parameter: this is the one removal beyond its letter, and it is still a removal.
7. OP-1.5's claim "IT IS COMPLETE": I removed (B)'s last item as listed and added NO line to (A) for the narrowing at first (REVIEW 4, C4-3: ONE line is added, OP-1.5 (E), with a pointer in (A); no mechanism) (the Pico walks the first fields it finds across all collections as one mixed map; the Pi reads the first collection's own report, which layer 1's selection already says). If the reviewer holds that the narrowing needs its own item in OP-1.5, that is one added line.
8. The pool's "8 x (48 + 4) = 416 bytes" and "52 bytes" in A2 are left as they were: without `nx` the slot is still 52 bytes with its alignment padding [INF, measured at Gate 3].
9. NOT part of 7 b, recorded because his other answers needed it: the register rows TOORID and POOLFULL (Domanda 10 a) and the answers noted in the places that said "put to him". A name check, found while writing: the log's verdict word is `toorid` in the spec's printer list and in the script (`VERDICT_NAMES`), while Domanda 10 wrote "toorid"; at revision 5 the word was `torid` in the spec and script; REVISION 5a (blind review 4, C4-4) renamed it `toorid` everywhere, one spelling.
10. What a judgement of the selected collection no longer sees: a refusal that only a LATER collection would raise (EXTUSAGE, TOORID, a shared report between two later collections, ...) no longer refuses the interface; the descriptor-wide causes (syntax, unbalanced items, an ID-less Input in a descriptor with IDs, a report longer than the MPS, the shared report with the SELECTED collection) still do. The truth fuzz shows the effect: the valid pads refused MALFORMED fall from about 4,950 to about 2,250 per 20,000 interfaces, because collections 1 and 2 are no longer judged (`response_7b_probes.txt` 7).
11. REVISION 5a (blind review 4, text fixes only): (a) C4-1 T-READER's "PADCLS count = px_walk + px_coll" -> "= px_walk" (OP-15.1; the same line as OP-11.5); (b) item 7's one line is added: OP-1.5 (E) and A5-N6 (E); (c) N4-1 px_coll = the sum of the records' `extra`, also on a refused interface; (d) N4-4, the self-test cases that are NEW in rdesc_check.py (not rewritten): GR (probe G reversed, expectations GR), GS2 (a report shared between the other collections leaves collection 0 driven), and the `cand=... extra=` line asserts of PADCLS. They test the narrowed rule; they add no mechanism.

## D. Evidence

Self-test OK; reviewer 3's p_targeted.py and p_c31.py, the earlier set A-G, the truth fuzz (2 seeds x 20,000), the differential fuzz against the unedited C walk (fuzz_on_r3: 0 raw and 0 of 1,583 projection mismatches; fuzz3 seeds 576, 1, 2: 0 of 9,000 raw, 0 of 4,776 projections), the 24-case port check: all in `response_7b_probes.txt`. For every descriptor, revision 5's line for collection 0 equals revision 4's (apart from `extra`); lines for later collections are gone, as the removal means. Timing: the question's "about 0.2-0.6 ms" CONFIRMED by the same arithmetic.
