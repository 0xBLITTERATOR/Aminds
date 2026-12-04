R0580 "Right Edge" - RELEASE DOCUMENT (DRAFT, revision 5)
==========================================================

Milestone      SIMD Paths (Roadmap v2.4 9B), its register; opened 2026-12-04 (state file, f477c1a2).
Status         Gate 0 DONE 2026-12-04 (branch r0580-gate0). Gate 1 DONE 2026-12-04 (Sonnet): specs/right_edge.txt revision 2. Gate 2 round 1 (Opus, blind) 2026-12-04:
               FAIL (docs/gate2/round1_review.txt: B1, MA-1, MA-2, m-1..m-14). Revision 3 (2026-12-04, Opus 5.5: a rule 14 deviation, Gate 1 revisions are Sonnet by rule 13;
               docs/gate2/revision3_record.txt): specs/right_edge.txt REVISION 3, the ADR drafts, the sitting plan. ONE QUESTION FOR FRANCESCO: docs/gate2/domanda_b1.txt (B1, where the
               picture starts on the left of a line whose window stays open across the wrap). Next (revision 3): his answer, then Gate 2 round 2 (Opus, blind). Gate 3 does not start before the
               revised ADR texts are ratified (Gate 2 n-5).
               REVISION 4 (2026-12-04, Opus 5.5, the escalated Gate 2; docs/gate2/revision4_record.txt): B1 ANSWERED, his "a: come gli emulatori (Recommended)"
               (docs/gate2/risposte_b1.md); specs/right_edge.txt REVISION 4 and the ADR drafts settled on it. No question for him is open. Next: Gate 2 round 2 (Opus, blind, a
               reviewer who has not seen round 1), then his ratification (specs section 11). Gate 3 does not start before it.
               REVISION 5 (2026-12-04, Opus 5.5, the escalated Gate 2; docs/gate2/revision5_record.txt): Gate 2 round 2 (Opus, blind) recommends PASS on three conditions
               (docs/gate2/round2_review.txt: MA-1, the one-point residue is WinUAE's alone; MA-2, "byte for byte" scoped to HSTART >= 15; MA-3, the ADR drafts swept). The conditions and
               m-1..m-11, n-1 are applied in the specification, the ADR drafts, the register row, the open questions, the sitting plan and this document. Next: the coordinator's
               line-by-line check against round2_review.txt (no round 3), then his ratification (specs section 11, items 1-14). Gate 3 does not start before it.
               REVISION 3 (MA-2): this document now states the specification's mechanism and figures. Where they differ, specs/right_edge.txt revision 3 governs the detail; this
               document outranks it (Manifest 11.1) and is kept equal to it. Revision 1's sections 1, 3, 4, 6 and 8 stated the $0F boundary (the frame reading R0579's B1 corrected) and
               Gate 0's figures; they are replaced below, and the old text is in git (commit 07b742ec).
Integrates     after R0579 (the visible area, RATIFIED 2026-12-04, commit 8cc8bc99 on r0579-gate0), serially (CONCURRENT_RELEASE_PROTOCOL rule 4).
Governing      Manifest v2.2; Roadmap v2.4; ADR-0037, ADR-0038, ADR-0039, ADR-0054, ADR-0066; ADR-0058 A5 (R0579's, ratified); reference/README.md.
Trigger        R0579's Gate 0, D3. The text he answered (R0579 docs/gate0/domanda.md:82 at 3442fe2b): the two emulators "lo spiegano tutti e due nello stesso modo: la figura
               continua fino allo spegnimento del segnale". His answer (risposte.md:18), verbatim: "a: adotto come ipotesi (Recommended)" - the emulators' explanation adopted as a
               recorded hypothesis, reopenable by a real-A500 test.

1. Purpose  (specs sections 0 and 1)
   When a program's display window ends past the right end of a line (DIWSTOP's HSTOP > 453; State of the Art uses 455 and 465), the picture continues after the line's wrap into
   the first periods of the next row, up to where the signal is blanked. Today both the machine and the Frozen Reference close the window at the line's end, so the right strokes
   of State of the Art's pictures are cut. R0580 corrects Denise in both trees; R0579 presents the columns where the strokes land.
   Where the picture line ends: AM_DEN_PICTURE_END_P = 15 lores positions into the next row (row period 30), from R0579's RATIFIED blanking start, BLANK_START_PERIOD 938 - 908 = 30
   periods (ADR-0058 A5, VA-1.1/VA-1.2). It is NOT colour clock $0F (lores 30, period 60): that was node004C's number read in the model's counter, the frame mix-up R0579's B1
   corrected; 30 survives only as a decomposition build (specs 1.5, RE-11.5).

2. Scope  (specs sections 2-4; supersedes revision 1's list)
   In:  Denise's horizontal window as a flip-flop on Denise's own line counter; the vertical state of the tail; the picture line's gate (B1; REVISION 4: his answer a
        settles its one detail); the sprite match on the same counter; the quiet run; the Frozen Reference's ninth correction (tag frozen-reference-r0580); State of the Art's golden
        regenerated and explained; ADR amendments (ADR-0037 A3, ADR-0038 A1, ADR-0039 annotation and Consequence, ADR-0054 A2, ADR-0066 annotation); the tests that pin the old
        window, amended where they live; R0580's own tests.
   Out: presentation (R0579); blanking as a modelled signal; NTSC long lines; a strobe bus slot (CC-24 not fired); the emulators' BPL1DAT gate on ORDINARY windows (U-D,
        R-DIW-BPL1DAT); the free-running counter in lines 0-8; any Manifest change.

3. The mechanism  (specs section 0; ADR-0037 A3 D-A3.1..D-A3.4, D-A3.9)
   c = 2 x hpos + (q >= 2) for hpos >= 1, 454 + (q >= 2) at hpos 0. The window flip-flop sets at c == HSTART and clears at c == HSTOP. A period of row v+1 whose lores position is
   below AM_DEN_PICTURE_END_P (15) takes line v's vertical state, latched at line v's last colour clock. The picture line's gate is cleared at AM_DEN_PICTURE_END_P and opened by
   the line's first BPL1DAT load or its own HSTART match (his answer a to B1, REVISION 4). in_window = vertical && flip-flop && gate. Sprites start at
   c == their horizontal position. The four bytes reset to 0. A window opened and closed on one line with HSTART from 15 to 255 and HSTOP up to 453 is today's interval, byte for byte;
   one whose HSTART lies inside the left blanking (HSTART 2..14; REVISION 5.1, O-3: was "below 15") waits for its first picture data, as both emulators (specs RE-2.6 (d); none of the 24 measured titles has one). (REVISION 5,
   MA-2: was "A window opened and closed inside 2..453 is today's interval, byte for byte".)

4. Effects  (specs 1.3, 5, RE-11; docs/gate2/evidence/b1_measurements.txt) - each figure labelled
   - golden/state_of_the_art: MEASURED on the probe at Gate 2 round 1's answer (B = 15, with the gate): 8,828 of 12,800 F lines change, frame hashes only (REVISION 4: 8,785 fields change on screen, band T); first field 243; every
     changed field differs only in the tail band (row periods 0..29), none in periods 30 and after. PROVEN only at Gate 3 on the real code (RE-11.5, T-GOLD). (Revision 1 said
     "8,832 ... measured on the host at Gate 0": 8,832 was Gate 1's probe without the gate; Gate 0 measured 8,833 at V-b.)
   - golden/capricorn_one, golden/workbench_13, Spooky Town: MEASURED identical on the probe at B = 15 with the gate (every F line); PROVEN at Gate 3 (RE-ID.4).
   - Other titles (Eon and R0565's nineteen games): MEASURED on the probe. The right tail appears, as in State of the Art, in arkanoid, tek_crapbox, turrican and toki (R0565's
     list names); the left edge of held lines (his answer a to B1) moves presented pixels in toki and turrican only (toki: a strip up to 32 lores wide, rows 40..252, where today
     the first 3-4 letters of the intro's text are cut); Eon changes one lores pixel in one field (the flip-flop itself, a
     Copper write moving HSTOP behind a closed window); every other title is identical to today. Per title: b1_measurements.txt. Gate 3 accepts each title only if its real-code counts
     equal that file's mode-4 cell, and no other title changes (specs RE-11.3; REVISION 5, m-4).
   - The Oracle at epsilon = 0 between the corrected Reference and the corrected machine: PASS on State of the Art in Gate 0's scratch rendering of both trees (without the gate);
     PROVEN at Gate 3 on four titles (RE-11.7).
   - Tests pinning the old window: four main Denise suites and three release suites, amended in place (RE-10.2); the seven guard scripts' "base + patches" facts (RE-12.4).
   - Cost: core 1 only; the Spooky Town rule-L leg is MANDATORY on F and on the RP2040 image (RE-L.2b), with the attribution rule R0579 handed over (RE-L.3b).

5. Gates and models (decided once at Gate 0: ESCALATED)
   Gate 1 Sonnet; Gate 2 Opus (gate-architecture-review); Gate 3 Opus (gate-new-mechanism-implementation); Gate 4 Sonnet unless escalated by Gate 3's findings; Gate 5 Sonnet.
   Gate 0 ran on Opus 5.5 (rule 14 deviation, recorded); revision 3 ran on Opus 5.5 (rule 14 deviation, recorded in revision3_record.txt); revision 4 ran on Opus 5.5 as the escalated Gate 2 (revision4_record.txt); revision 5 too (revision5_record.txt).

6. Acceptance  (specs sections 5, 7, 8, 9; replaces revision 1's "to be written at Gate 1")
   - Both trees: the rule pinned by T-WIN W1..W13 (W13 the gate), T-QUIET-EQ, T-DIFF, T-TEXT, T-SPELL, T-LAYOUT, T-COUPLE; 49 mutants, each killed.
   - golden/state_of_the_art regenerated only if every changed field is explained by band (the tail, periods 0..29); the other goldens bit-identical; any unexplained difference
     returns to Francesco.
   - Every other title run on the host: equal to its mode-4 cell of b1_measurements.txt (F lines; presented fields, T and H), and nothing else changes; otherwise it returns to
     Francesco (specs RE-11.3; REVISION 5, m-4).
   - The Oracle frames and audio PASS, epsilon = 0, on State of the Art, Capricorn One, Workbench 1.3 and Spooky Town.
   - check_reference_frozen.sh "plus 9 correction(s)"; the seven guard scripts' "base + patches" facts apply the ninth patch;
     tests/check_smp_barrier.sh's Reference pins and CS7's declared hunks move with it (specs RE-10.2; REVISION 5, m-7).
   - check_cck_structure.sh run on every delivered image, and on the P image also against R0579's kept arm.
   - The full verify on a clean clone: 0 FAIL.

7. Bare-metal target validation
   Francesco's alone (specs section 9, docs/gate1/sitting_plan.txt): the board Oracle (H image) on State of the Art; his look at the right strokes on the F image after R0579; the
   Spooky Town rule-L leg on F and on the RP2040 image, with "NOT ATTRIBUTED" for a failure after the base's last menu-closed reading and one base reading proposed in that case.
   Never attempted or simulated by the session.

8. Unsettled and residual rows  (specs section 12)
   U-H the hypothesis itself (real A500), U-A the counter's alignment, U-B the blanking edge's position on a real screen, U-N NTSC, U-S lines 0-8, U-D the emulators' BPL1DAT gate on
   ordinary windows, U-V vAmiga's vsync set, U-C collisions outside the window, U-L the board cost, U-PHASE (carried by R0580). Rows: R-DIW-WRAP-HW (with the left-edge bands 4b, 4c, 4d; REVISION 5, m-2: 4d added),
   R-DIW-NTSC, R-DIW-STREQU, R-DIW-BPL1DAT (with the point at the load, against WinUAE only), R-DIW-PICEND-COUPLING; R-PA-ROW-ORIGIN fired; R-PA-PICO-LAG closed by the P leg when it holds.
