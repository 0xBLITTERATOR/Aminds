# R0576: Gate 2 attempt 4, dispositions (revision 5a: text fixes only), 2026-11-30

Review: docs/gate2/blind_review_4.md (PASS WITH CONDITIONS). Fresh ratification check: docs/gate2/question_check_ratifica_fresh.txt. No src/ or include/ touched; nothing built or run on the board.

- C4-1 APPLIED: SPEC OP-15.1 T-READER "PADCLS count = px_walk" (was px_walk + px_coll); listed in removal_7b.md C11.
- C4-2 APPLIED: ADR-0090 A5 Conventions, the dt criterion row: "worst call (0.6 ms)".
- C4-3 APPLIED: SPEC OP-1.5 (E), one line, no mechanism (first joystick with a hat and no buttons, second complete: the Pi refuses STRUCT, the Pico's walk drives a mixed map); pointer in (A); mirrored in A5-N6 (E); removal_7b.md C7 and C11.
- C4-4 APPLIED: `toorid` everywhere (SPEC OP-11.1, OP-12.2 table TOORID, rdesc_check.py VERDICT_NAMES/cref/self-test, removal_7b.md, NATIVE_USB_INPUT_MILESTONE_STATE.md R-USB-PAD-TOORID row, ratifica.txt); `rdesc_check.py --selftest`: OK.
- N4-1 APPLIED: px_coll = the sum of the records' `extra` (SPEC OP-11.2 and the OP-11.1 counter text), also on a refused interface, 0 for a 0/0 record.
- N4-2 APPLIED: A5-N7 records 7 b, 8 a, 9 a, 10 a as answered (verbatim file cited); the register sentence lists DPAD once and gives MULTIPKT "his Domanda 8 a".
- N4-3 APPLIED: the stale collection-level / descriptor-level comments in rdesc_check.py reworded.
- N4-4 APPLIED: removal_7b.md C11 lists the new self-test cases (GR, GS2, the cand=/extra= asserts).
- sitting_plan.txt header: revision 5 (5a), Domande 5-10 answered, D1-D10.
- ratifica.txt: fresh check points 1-4 (sitting_plan label, 64-byte limit, "visible in the log" except stick+cross, LONG also covers a projection over 1,024 bytes); attempt 4 line added.
- Revision: SPEC and ADR drafts stay revision 5 with a "5a" note in the change list (text fixes only); no R0575 precedent for a bump was found.
