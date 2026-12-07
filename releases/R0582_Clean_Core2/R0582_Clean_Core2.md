R0582 "Clean Core2" - RELEASE DOCUMENT (DRAFT, REVISION 3, 2026-12-07)
==========================================================
Model in force: Sonnet 5.5 (claude-sonnet-5-5), Gate 1 revision 3 (the Gate Model Policy's default). REVISION 3 answers Gate 2 round 2 (Opus 5.5: PASS WITH CHANGES, R-1..R-4 required and text only, N-1..N-8: docs/gate2/gate2_review_round2.txt); the answer finding by finding: docs/gate2/gate2_reply_round2.txt. Changed here: the Status block (stale lines removed, N-7), sections 3, 4 (R-4), 9 and 10 (R-1, R-2). Revision 2's header follows. REVISION 2 answers Gate 2 round 1 (PASS WITH CHANGES, B-1..B-4, N-1..N-13: docs/gate2/gate2_review_round1.txt); the answer finding by finding: docs/gate2/gate2_reply_round1.txt. Changed here: the header (state file :279, N-9), section 2 (the Arm manual, N-9), section 3 (scope), section 4 (the late-field rule with its true figures: B-3, B-4), section 7 (the reader: B-2), sections 8-10.

Milestone      SIMD Paths (Roadmap v2.4 9B), its register row R-CLEAN-CORE2 (state file :279, opened parked by R0562's freeze, opened as a release by his 2026-12-07 words).
Status         Gate 2 round 2 DONE 2026-12-07 (Opus 5.5, delta check): PASS WITH CHANGES (B-2, B-3, B-4 resolved; B-1 incomplete: R-1..R-4, text only). REVISION 3 of the Gate 1 documents written 2026-12-07 (this file, specs/clean_core2.md rev. 3, docs/gate1/adr_0084_a_draft.txt rev. 4, sitting_plan.txt, clean_timed_model_r3.py.txt and clean_timed_model_out_r3.txt, docs/gate2/gate2_reply_round2.txt); NEXT: his question-check (a fresh agent, docs/gate2/question_check_ratifica.txt) on the Italian page docs/gate2/domanda_ratifica.md, then HIS RATIFICATION. (Gate 2 round 1 DONE 2026-12-07, Opus 5.5, blind: PASS WITH CHANGES, B-1..B-4, N-1..N-13: revision 2.)
               Gate 0 DONE 2026-12-07 (Opus 5.5, a recorded rule-14 deviation; branch r0582-gate0): docs/gate0/. His four answers 2026-12-07 recorded word for word in docs/gate0/risposte.md.
               Gate 1 DONE 2026-12-07 (Sonnet 5.5): specs/clean_core2.md revision 1; docs/gate1/adr_0084_a_draft.txt (ADR-0084 Amendment A-4, revision 2 of proposal B); docs/gate1/sitting_plan.txt;
               docs/gate1/clean_timed_model.py.txt and clean_timed_model_out.txt (the timed model's numbers for his choice of rule); docs/gate1/gate1_record.txt.
               Next [r3, N-7: the earlier line "Gate 2 (Opus, BLIND, attempt 2 on revision 2 of proposal B)" is DONE and superseded by the Status above]: HIS RATIFICATION of ADR-0084 A-4 and his choice of the late-field rule. Gate 3 (Opus) does not start before it.
Integrates     ON TOP OF R0581 (Full Height, branch r0581-gate0, NOT FROZEN, PARKED by his "a: aspetta R0582"), by his Q3 "b: base il ramo di R0581". R0582 builds on unfrozen work and CANNOT FREEZE WITHOUT R0581 (his words).
               Integration into main is serial (CONCURRENT_RELEASE_PROTOCOL rule 4); the order is OPEN (section 8).
Governing      Manifest v2.2 (4.4 scanline determinism untouched; 6.3; 6.4); Roadmap v2.4; ADR-0084 (the flip core) and the amendment this release proposes; ADR-0052 A1; ADR-0079 D2.3; ADR-0058 A6 (R0581's clean range);
               ADR-0059 D3; ADR-0085 A4.
Trigger        R0581's sitting S2 (2026-12-07): rule L FAIL at Spooky Town's t = 10 (lead_min_us -9,700, limit -5,000; 69 late fields). His route answer "c: tutt'e due in parallelo", then, after R0581's third round
               stopped without code, "a: aspetta R0582". The clean costs core 0 about 560 us a field on the tall frame; removing it is larger than R0581's whole added cost (146-163 us).

1. WHAT THIS RELEASE CHANGES A DECISION OF HIS (said plainly, for the ratification)
   THIS RELEASE CHANGES HIS R0546 DECISION A-Q1 (xii) "the clean on core 0" AND ADR-0084 D4.7 ("The clean stays on core 0, before the publication ... core 2 does not clean"), WITH HIS KNOWLEDGE: he opened the
   work himself (his R0581 S2 "c: tutt'e due in parallelo", and Q1 a, Q2 a, Q3 b, Q4 a of 2026-12-07, verbatim in specs/clean_core2.md CC-0.2 and docs/gate0/risposte.md). His R0546 words that are changed:
   "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b" (docs/adr/0084-flip-core.md:3); his R0546 Q1, "R0546: Q1 a; Q2 a; Q3 a; Q4 una release; Q5 sì; Q6 sì, foto; Q7 a; Q8 a; Q9 sì; Q10 sì, ADR-0084, Opus.",
   whose ADR reading is "the flip worker on core 2, the drain, draw and clean staying on core 0 (D1, D4)". The ratification question will say: "cambia la tua decisione A-Q1 (xii) e D4.7".

2. Purpose  (specs CC-1..CC-4)
   Today core 0 cleans (dc cvac, to RAM) every published picture buffer before it publishes it, so that the display's scan-out finds nothing dirty in a cache: 27,832 lines, 1,781,248 bytes, about 560 us a field on the
   tall frame [COMPUTED at the one measured rate]. From R0582, core 0 publishes WITHOUT cleaning. Core 2 (the flip worker, which today works about 0.3 percent of each 20 ms) watches the publication cell while it waits for its next
   target; when core 0 publishes a field it executes a memory barrier (dsb sy: the Arm manual requires A DMB or A DSB between its acquire of the publication and the first dc cvac, DDI 0487 D7.5.9.15; the DSB is this release's choice, B2.6.9; the DMB is not pursued), cleans the newest
   publication's buffer (one noinline function, fw_clean), executes the second barrier, records the publication's sequence number as cleaned, and posts the buffer to the firmware only when its clean is complete.

3. Scope  (specs CC-1, CC-9, CC-14)
   In:  am_fb_rpi4_fc_publish_closing (the clean leaves it; one dsb sy stays before the stamp); the flip worker (smp_flip_worker_main.c: the head poll in the spin, fw_clean, the mark, the post after the clean, two new
        status values); smp_flip_cells.h (three ctl fields, two stat values, the shared span function and take/mark logic); main.c (fc_start fills the ctl words and asserts alignment, the status printer, one boot line);
        tests/check_flip_worker.sh and flip_worker_scan.py (F4, F6, F9 amended, F11 new); the checks of earlier releases that pin the publication's clean (specs CC-15.12: R0555 S1, R0546's check_publish_clean.sh / run_publish_nohook_test.sh / build_flip_images.sh readback, R0562 P7, R0581 Q10 / common_fh.sh / test_clean_fh.c, check_flip_log_grammar.sh FG4 and FG7: each amended where it lives, the CLAUDE.md exception for the frozen ones, the R0581 ones tied to the freeze order);
        ADR-0084 (Amendment A-4, 31 rows of Amends in docs/gate1/adr_0084_a_draft.txt A-4.6 [r3: rows 29-31 new: the frozen view's twenty-fourth layer R0582_DECLARED, R0562's probe readback, R0562's refusal text annotated]: ADR-0084 D1-D7, D12, Note of 2026-10-31, ADR-0056 D7's annotation, ADR-0085 D7.1 and T-PUB, ADR-0052 A1, ADR-0059 D3, ADR-0079 D2.3, ADR-0085 A4, ADR-0058 A6, register rows R-HOOK-L2 and R-CLEAN-CORE2, and the checks of other releases that pin the publication's clean:
        R0555 S1, R0546's three, R0562 P7, R0581's Q10/seam/case (1), check_flip_log_grammar.sh FG4/FG7); the accessor am_fb_rpi4_clean_stride and the pure helper fc_ctl_fill_clean (new, on the declared function list).
   Out: the machine (src/machine, include/, reference/, golden/: untouched; no Frozen Reference correction; no Manifest change); the not-started path (am_fb_rpi4_flip keeps core 0's clean); init's whole-grant clear;
        flip_cal.c; the USB worker on core 3; Denise's worker on core 1; the governor's pacing; config.txt. No P (RP2040) image (his "c: non mi serve piu' il Pico"). No VideoCore use. No probe boot before ratification (his Q4 a).

4. The late-field rule: WHAT HE CHOOSES AT RATIFICATION (specs CC-8; the timed model revision 2's numbers are in section CC-8.3, docs/gate1/clean_timed_model_out_r2.txt)
   A publication that arrives less than the clean's duration C before a target has its clean unfinished at the target (about C/P of the fields: 2.8 percent at C = 0.56 ms on the beat [MODEL]). Two complete rules:
   L1 "post late" - the new picture is posted late: by up to C (mean 270, max 558 us at C = 560; 2.80 percent of the flips) when one publication arrives a field, and by up to 2C (about 1.1 ms) when
        two publications arrive within C [r3, R-4: the BOUND is the code's; the FREQUENCY is NOT KNOWN: the model's "about 0.03 percent of the flips" assumes 2 percent of paired cuts, R0582's own choice (not R0546's: R0546's value is 0), and is pessimistic against the board's fdrop, 48 of 18511 publications, 0.26 percent, R0581 S2 at t = 380] of each other (core 2 takes the newest publication at the END of the clean in progress, and if it is a newer one it cleans it then: specs CC-4.5) [MODEL, revision 2; revision 1 said "up to C, max 558" and was wrong
        for two close publications, Gate 2 round 1 B-3]; no repeat added while the display's latch slack exceeds C; no guard, no lagged state, D4.4's take rule unchanged.
   L2 "show the old one again" - the old picture is shown once more on those fields, to post on time. Its guard is NOT a ratified constant (revision 1 said it was: false, Gate 2 round 1 B-4): core 2 times every clean already, and the guard is the
        largest clean it has measured so far (one private word; the first clean starts on sight): +105 repeats and +97 cuts per 12,160 flips at C = 560 (+0.9 percent), +1.5 percent if one clean in 200 is slow (the guard then stays high for the boot),
        +2.6 percent at C = 1,800 [MODEL]; one more private state word and its test; D4.4's take rule amended (tail stops at the taken slot). The oracle guard (core 2 knowing C: +0.8 percent) and a fixed 1,800 us guard (+2.4 percent) are shown only as variants.
   Recommendation: L1 (Gate 0's, kept after the numbers and after the guard's premise was corrected). The sitting measures C (fcmax) and the late fraction (fcl; a per-window fcl above 5 percent is expected: the late fraction is bursty by window); outside 0.4-1.8 ms the question returns to him. The rule is HIS: the choice is not made by this document.

5. The expected effect, said as an interval (specs CC-3.3; no probe boot, his Q4 a)
   Core 0 saves up to 560 us a field (505 on a 512 frame) MINUS an unmeasured interference: lines still in core 0's L1 when core 2 cleans them are serviced by core 0's L1, but its data cache is 32KB (at most 512 of the 27,832 lines, 1.8 percent); the larger channel is the shared L2 and the DRAM traffic while core 0 draws the next field [INFERRED, N-8]. What matters is the yield y in [0, 1].
   R0581's t = 10 window passes if y >= 15 percent (about 84 us a field, on k >= 56 fields of accumulated deficit); it returns to R0580's reading if y >= 27 percent [MODEL on two estimated slopes]. The sitting measures it.
   Core 2's load rises from about 0.3 to about 3.1 percent of a period [COMPUTED], if its clean runs at core 0's rate (not known: the sitting's fcmax).

6. Gates and models (decided once at Gate 0: ESCALATED, new architecture: a cross-PE cache-maintenance contract)
   Gate 1 Sonnet; Gate 2 Opus (gate-architecture-review, BLIND); Gate 3 Opus (gate-new-mechanism-implementation); Gate 4 and 5 Sonnet; Fable (gate-deep-investigation) only for a named finding, none is asked: the DMB is not pursued (Gate 2 round 1 N-7). Gate 0 ran on Opus 5.5 (a rule-14 deviation, recorded in its research.txt).

7. Acceptance  (specs CC-14..CC-17)
   - Host: the new tests (T-ID with its declared function list, T-RANGE, T-PUBLISH, the explorer with M6 and its mutants, T-TIMED, T-THREADS, T-F, T-GRAMMAR, T-CCK) green, every mutant of CC-16 killed; the full verify on a
     clean clone: 0 FAIL; every src/machine object byte-identical; the host Oracle at epsilon = 0 on State of the Art, Capricorn One, Workbench 1.3 and Spooky Town, exports cmp-equal to R0581's;
     check_cck_structure.sh on the delivered F image against R0580's base (expectation SAME, a hypothesis; DIFFERS is reported and the sitting carries the row anyway).
   - Board, his alone (docs/gate1/sitting_plan.txt): ONE boot of ONE image, R0581+R0582 on the tall frame; rule L on Spooky Town to t = 365 as R0581 defines it (lead_min_us >= -5,000 in every 5 s window, ratio 100,
     throttled 0 from t = 35, menu closed); fstall, fmis, mix 0; no streaks and no tearing by his statement; fcmax and fcl recorded (not judged); lag noticed recorded (not a fail). No 256-line R0582-only image.
     THE READER [r2, B-2] evaluates and prints EVERY row; the verdict is the highest of a ladder in which his streaks and tearing, and a clean that never ran (fcmax = 0 while fl grows by 2 or more), decide BEFORE rule L,
     and the REPORTED rows (fcmax above 1,800 us, lag noticed, not taller) are printed beside every verdict and never decide it; a capture with a rule-L failure AND a seen streak reads STOP with the rule-L failure printed under it.
     Bare-Metal Target Validation is performed by Francesco alone; this Gate attempted nothing and simulated nothing.

8. Open points (his words leave them open; asked at the freeze, written as open in the sitting plan; neither is needed before the sitting)
   (a) the FREEZE ORDER of R0581 and R0582 ("Dopo la congelata di R0582, R0581 ci si appoggia sopra" against "R0582 non puo' congelarsi senza R0581"); the consequence his answer needs in view: R0581 frozen ALONE first would freeze a tall frame that failed its own rule L on its own image (S2, t = 10), so "R0581 first" is coherent only as both releases in one step; (b) the IMAGE ON WHICH R0581'S OWN RULE L IS READ (R0581's spec
   reads it on R0581's image, which read -9,700; his Q1 a suggests the combined image; a reading, not his word). Also open until ratification: the late-field rule; the one kept dsb sy on core 0; the cells' two new status values
   (the stat span is full afterwards); the DMB: NOT PURSUED (recorded; no live register row).

9. Unsettled and residual rows  (specs CC-19)
   U-1 core 2's clean rate; U-2 the yield on core 0; U-3 the display's latch slack for a late post; U-4 linear scaling of the one measured clean rate; U-5 the DMB form (not pursued) and dsb ish; U-6 the PoC assumption and the chain's
   last link (a hypothesis, tested by his eyes for streaks); U-7 R0581's round 3 if it ever returns with DC ZVA; U-8 the two open points. Rows: R-CLEAN-C2-RATE, R-CLEAN-LATCH new (R-CLEAN-DMB not opened: DMB not pursued); R-HOOK-L2 annotated;
   R-CLEAN-CORE2 closes at the freeze; R-FLIP-CADENCE and R-FLIP-LATENCY are touched, recorded, not judged (A-Q4 (b), F-1 (a)).

10. What he ratifies  (docs/gate1/adr_0084_a_draft.txt A-4.Q; the line is "R0582 A-4: ratifico" with his answers)
   The late-field rule (L1 or L2: with L1's true bound and L2's self-measured guard); that this changes his A-Q1 (xii) and D4.7; the barrier (dsb sy, two a clean; the DMB not pursued); the mark (sequence, newest slot only); the cells (three ctl fields, two stat values, the
   status keys, the boot line, FC_STATE_SPAN_FAULT with its WARNING); the amended checks of other releases (A-4.6 rows 15, 17-31, with the frozen view's twenty-fourth layer, R-1, and R0562's two artifacts, R-2); the F-rules (F4, F6, F9 amended, F11 new); the kept dsb sy on core 0; the paths (the cut-off recipe also cleans on core 2; the not-started path unchanged); the sitting (one boot, no probe first,
   no 256-line image; R0582 cannot freeze without R0581); the register rows. [r2] Before it reaches him the text goes through his question-check rule (a fresh agent rechecks every figure and premise), after the Gate 2 delta check.
