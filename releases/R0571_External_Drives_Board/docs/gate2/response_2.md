R0571 Gate 2 narrow attempt 2 - the response: every finding of docs/gate2/blind_review_2.md (commit ea247e94) disposed by id

Date: 2026-11-24. Branch r0571-gate0. Opus 5.5 (claude-opus-5-5), the model the subagent was given (a Gate 1 rework; rule 13 names
Sonnet for Gate 1: a recorded rule-14 deviation). Texts only: no src/ change, no build, no run.
Revised: docs/adr_0092_draft.txt (revision 2.1), specs/external_drives_board.txt (revision 2.1), R0571_External_Drives_Board.md (the
revision named), docs/gate0/risposte.md (the dated note, corrected in place; his answers untouched), docs/gate1/ratifica.txt (rewritten),
EXTERNAL_DRIVES_MILESTONE_STATE.md (the P2 row). Every anchor below re-read at the branch head.

======================================================================
CONDITIONS
======================================================================

C2-1 ACCEPTED (annotation, the review's first fix). Verified: ADR-0086 D7.6 keeps ADR-0071 D6's restore for REFUSED_PENDING "in every
     image" and D7.2's row reads "empty, the incoming pending", `current` on the incoming (docs/adr/0086-disk-menu.md:194, :219;
     main.c:3079). D7.1a's XD reading (DF0 in, `current` back on `prev`, when another drive's swap is pending) is new. Applied: ADR-0092
     D7.1a states it; ADR-0086 D7.2 and D7.6 are ANNOTATED for XD images (the Amends table row, which replaces "not touched"; Scope;
     D12.6); P3's obligations gain the menu's row and status text for that case; ratifica.txt question 4 lists the annotation and no
     longer says "l'ADR-0086 non si tocca"; question 3 (a)'s reason now reads "l'emendamento dell'ADR-0086 resta a P3". A separate
     outcome name (the review's alternative) is not taken: it would add a value to ADR-0086 D7.2's enum, an amendment, which is P3's.

C2-2 ACCEPTED. Spec 11.5 and ADR D11: in the XD view check_rpi4_boot_image.sh pins am_storage_read_config to exactly one call, in the
     boot stop, and am_storage_identify to exactly two sites, the power-on loop and the gesture block; X28 extended to "a third identify
     call site or a second read_config call".

C2-3 ACCEPTED (all three parts). ratifica.txt question 2 (a)'s cost now says that what Kickstart 1.3 does with DF0 empty and DF1 loaded
     is not yet known and that Gate 3 tries it on the PC before the freeze. The run: spec 13.5a K-DF1ONLY, by R0570's Kickstart method
     (releases/R0570_External_Drives_Profile/tests/host/kickstart_r0570.sh): profile a500_pal_df1, no DF0 diskette, a diskette in DF1,
     6,000 fields; DF1's identification, polls, CHNG*, track reads, whether the guest boots from DF1 or stays at its insert-a-disk
     screen (from counters and the frame hash, no pixel), the free memory; recorded, not asserted (ADR-0092 D5.4). The mutant for (b):
     X27b, "under (b), DF1 loaded although DF0's power-on failed", killed by T-PON's (b) case.

C2-4 ACCEPTED. Verified: the self-test loads a synthetic ROM and resets before the shutdown (main.c:3618-3632); am_machine_shutdown
     unwires nothing (am_machine.c:935-970: it flushes the drives and clears `initialized`); am_bus_init zeroes the whole bus
     (am_bus.c:596); init re-initialises the three units whatever the profile (am_machine.c:185-190). T-LIFE reworked (spec 13.3a):
     (i) forward, the board's sequence with the synthetic ROM and reset, shutdown, init_with_profile with each PAL object, the Kickstart
     ROM, reset, 200 fields (past the identification burst at field 104), every barrier hash equal to a fresh composition's; (ii)
     reverse, df1_df3 for 200 fields, shutdown, a500_pal for 200 fields, equal to a fresh a500_pal. X31 REDEFINED: a scratch copy of
     am_bus.c without am_bus_init's memset, so the df1_df3 lifetime's wires and drv_next survive into a500_pal; (ii) should kill it at the
     burst [INF]; if Gate 3 finds it survives, it is declared equivalent with that run as the argument.

C2-5 ACCEPTED. (1) Context 10 now cites PLATFORM_INPUT_MILESTONE_STATE.md:300 for the long-first-stop attribution and grades it as that
     row's own conditional inference ("The fix, if the board confirms it ..."), [INF]. (2) D7.4 and spec 7.4 cite ADR-0071 "What does
     not change" (0071:88), annotated by ADR-0086's row 14a (0071:90; 0086:265). (3) D5.4 and spec 6.1: the insert refusal's return is
     at main.c:2138 (the block :2134-2138).

C2-6 ACCEPTED. risposte.md's dated note now says "The W1 part of the question above MISSTATED THE COST" and that option "a"'s own text
     gives no cost, with a correction mark; his answers are untouched. ADR D1 and the Status line say "the W1 part of the question put to
     him". ratifica.txt question 1 says "Nella domanda su W1 ti avevo scritto".

======================================================================
NOTES
======================================================================

N2-1 ACCEPTED. Question 1 now says the 181-333 ms first stop after idle already happens today with DF0 alone, and that (a) adds to it
     only if the stop is per file.
N2-2 ACCEPTED. Context 10 carries "two unrecorded" and the 50,682 us stop and is declared the reference for every write-through figure;
     spec 7.1 refers to it.
N2-3 ACCEPTED. D4.2 and spec 4.2: the CONV-SD8 words, g.mark and g.has_mark among them (set by a successful load,
     am_storage_rpi4.c:863-864), are "set and reset" only by a load into rec 0.
N2-4 ACCEPTED. The Alternatives say about 14.1 KB, as D4.1.
N2-5 ACCEPTED. The spec's first line names revision 2.1 (and the Release Document's Scope heading).
N2-6 ACCEPTED. D5.2 and spec 6.1 (a): the loop reads s->count and s->name[] directly; ks_dm_entry is a pattern only, compiled only with
     AMINDS_DISK_MENU, and is not called.
N2-7 ACCEPTED. D5.4 states it; spec 8.3's selftest gains the case (an XD capture with no DF0 `[BM]` line is REFUSED by the existing
     check at board_compare.sh:359).

======================================================================
WHAT HE SEES
======================================================================
The four questions of ratifica.txt: W1 re-confirmed (with N2-1's clause), C-3 (with C2-3's unknown and its Gate 3 run), X1, and the
ratification (with C2-1's annotation of ADR-0086 in its list).
