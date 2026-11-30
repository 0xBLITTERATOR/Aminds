# R0576 - Every standard USB HID joystick on the Pi's own USB (R-USB-OTHERPAD; Native USB Input P5b)

**Status (2026-11-30): Gate 2 done after four blind rounds and 7 b; RATIFIED 2026-11-30 ("a: ratifico (Recommended)"); Gate 3 after R0574 is merged and the S3b log is read. His answers to Domande 7-10 (`docs/gate2/risposte.md`: 7 b, 8 a, 9 a, 10 a) are recorded; 7 b is applied as ONE removal (specification revision 5, ADR-0090 A5 and ADR-0093 A2 drafts 5, `rdesc_check.py` revision 5; `docs/gate2/removal_7b.md` lists every clause for a narrow check; probes `docs/gate2/response_7b_probes.txt`; the time estimate redone: about 0.2-0.6 ms, confirmed); the register rows MULTICOLL, MULTIPKT, DPAD, LONG, TOORID, POOLFULL are in `NATIVE_USB_INPUT_MILESTONE_STATE.md`; the ratification sheet is `docs/gate2/ratifica.txt` (question: "R0576: ratifichi la specifica (revisione 5) e gli emendamenti ADR-0090 A5 e ADR-0093 A2?") with `docs/gate2/question_check_ratifica.txt`; a fresh-session check of its wording is owed before it is put. Before this: Gate 2 attempt 3 applied; ratification next (blind review `docs/gate2/blind_review_3.md`, Opus 5.5, PASS WITH CONDITIONS, C3-1..C3-3 and N3-1..N3-5; dispositions `docs/gate2/response_3.md`, probes `docs/gate2/response_3_probes.txt`; specification revision 4, ADR-0090 A5 draft 4, ADR-0093 A2 draft 4, `rdesc_check.py` revision 4; the questions are now four, Domande 7-10, with Domanda 7 recommended b). Before it: Gate 2 attempt 2 APPLIED (narrow blind review `docs/gate2/blind_review_2.md`, Opus 5.5, PASS WITH CONDITIONS, C2-1..C2-10 and N2-1..N2-7; dispositions `docs/gate2/response_2.md`, the reviewer's probes before and after `docs/gate2/response_2_probes.txt`; specification revision 3, ADR-0090 A5 draft 3, ADR-0093 A2 draft 3; attempt 1 was `docs/gate2/blind_review_1.md`, `response_1.md`). The reviewer judged that no further full review is needed; NEXT: the coordinator's check of revision 4's change list and of the questions' wording, then his answers (Domande 7-10) and his ratification.** The receiver's section and HP1 are still [PENDING S3b].
Gate 0 is done: his answers D1 b, D2 a, D3 a, D4 a (`docs/gate0/risposte.md`); Gate 1's D5 a and D6 a (`docs/gate1/risposte.md`): the new selection piece is Pi-only by placement, `src/hal/rpi4/am_hid_select.{c,h}`, `src/hal/usbhid/` untouched.
Specification `specs/usb_other_pads.md`; ADR drafts `docs/adr_0090_a5_draft.txt`, `docs/adr_0093_a2_draft.txt`; Gate 1 questions `docs/gate1/domande.md` (answered) and `docs/gate1/question_check_gate1.txt`; **Gate 2 questions `docs/gate2/domande.md` (Domanda 7, several joystick collections in one interface; Domanda 8, a report longer than one USB packet; Domanda 10, the Pi-only limits the Pico does not have; Domanda 9, a cross of four D-pad usages or buttons; NOT YET ASKED) with the author's check `docs/gate2/question_check_gate2.txt` and the fresh-session checks `docs/gate2/question_check_gate2_fresh.txt` (the first wording) and `docs/gate2/question_check_gate2b_fresh.txt` (revision 3's wording; its corrections are applied)**;
sitting plan `docs/gate1/sitting_plan.txt`; the check for the receiver's descriptors `docs/gate1/rdesc_check.py` (rewritten at Gate 2; self-test `docs/gate2/rdesc_check_selftest.txt`); the records `docs/gate1_record.md`, `docs/gate2/response_1.md`, `docs/gate2/response_2.md`. No `src/` change, nothing built, nothing on the board. Next: the narrow re-check by a fresh reviewer (the coordinator names it), his answers to Domande 7, 8 and 9, the S3b log of R0574
(the receiver's if1/if2 `rdesc` records and HP2, run `rdesc_check.py` on it; a DRIVEN prediction returns the release to him: spec OP-12.5), his ratification; Gate 3 only after R0574 is frozen and merged.

**Milestone:** *Native USB Input* (`NATIVE_USB_INPUT_MILESTONE_STATE.md`, row P5b and register row R-USB-OTHERPAD). Branch `r0576-gate0` from `main` 7b1616e4.

**Model:** Sonnet 5.5 at every gate (rules 10-13) as decided at Gate 0; Gate 1 found NEW ARCHITECTURE in the recommended path (spec 21: the walk joins the K range; a Pi-only wrapper unit; the pad as state with a deferral; per-pad slots): Gate 2's reviewer is the coordinator's decision, recommended Opus.
Gate 0's text said: the same pattern as R0574 (units, glue file, wire, counters), no new architecture in the recommended path. Named single escalations only (research section 9): a Gate 2 finding that the K range needs a third range or a changed rule,
an unexplained rule-L finding, the identity switch needing a new mechanism. Two options he could choose would be new architecture and would escalate: a second joystick port (changes the packet contract shared with the Pico), XInput pads (a vendor-class driver). No deviation.

## What opens it
His words of 2026-11-26: "Ok comunque vorrei che alla fine funzionino tutti i joystick usb standard" (R0574's E1 a, "solo Competition Pro", was given with that price).

## Scope (his answers applied; the texts are specs/usb_other_pads.md)
- In: a joystick or gamepad by its report descriptor (HID Usage 0x04 / 0x05, then the Pico's structural rule: a hat or an X/Y pair and two buttons) on any class 3/0/0 interface of any device, walked on core 3 into a per-pipe map; per-pipe state, the Report ID checked; the guest sees one switch state on the second port;
  the receiver 3151:4011's if1/if2 read first and kept from taking a joystick's place; the Competition Pro's named path unchanged.
- Out (unless he decides otherwise): XInput and other non-HID pads; a second joystick port; the RP2040 firmware; the mouse; the machine; the F12 menu.

## Gates
| Gate | what | state |
|---|---|---|
| 0 | facts, probe, questions | DONE 2026-11-30; his answers D1 b, D2 a, D3 a, D4 a recorded |
| 1 | specification, ADR amendments (ADR-0090 A5, ADR-0093 A2), sitting plan | DRAFTS DONE 2026-11-30 (`docs/gate1_record.md`); receiver section [PENDING S3b]; two questions to him |
| 2 | blind review, his ratification | THREE ROUNDS AND 7 b DONE 2026-11-30 (his answers 7 b, 8 a, 9 a, 10 a; spec revision 5); RATIFICATION NEXT (`docs/gate2/ratifica.txt`). Earlier: ATTEMPT 1 DONE 2026-11-30 (PASS WITH CONDITIONS), APPLIED (spec revision 2); ATTEMPT 2 (narrow) DONE 2026-11-30 (PASS WITH CONDITIONS, C2-1..C2-10), APPLIED (spec revision 3); a narrow re-check of its fixes next, three questions to him (Domande 7, 8, 9) after a fresh-session check, then ratification |
| 3 | tests then code, host | after R0574's freeze-merge only |
| 4 | the sitting, his alone | - |
| 5 | freeze, merge | - |

## Dependencies and merge order
R0574 (P5) is NOT frozen and NOT on `main` (Gate 3 done at head 12d771b4, S3b pending). R0576 builds on its unfrozen artifacts (usb_ptr.c, the `pk` field, the `ptt` cell, the `rdesc` records, A4/A1 texts): by CONCURRENT_RELEASE_PROTOCOL rule 3 (first bullet) and rule 4,
**R0576's code is cut from `main` only after R0574 is frozen and merged**; integration order R0574 -> R0576. Gates 0-2 are texts and run now, with a re-read note if R0574's Gate 4 changes a clause. Declared regions (expected, all shared with R0574): research section 5.2.

## Risks
K1 the walk on core 3 and the K range's closed lists (research 6). K2 the receiver's unknown descriptors (needs the S3b log). K3 a pad that drops or changes identity at the descriptor request (HP2, research 7.1, 7.3). K4 defects of the shared walk found by the probe: it ignores the collection, Push/Pop and the Report ID
(research 3.4, 3.5; editing a unit shared with the Pico versus a Pi-side wrapper is a Gate 1 decision). K5 the Pico's own live-map overwrite (research 1.3). K6 rule L on its own image.
