R0580 "Right Edge" - RELEASE DOCUMENT (DRAFT, Gate 0)
=====================================================

Milestone      SIMD Paths (Roadmap v2.4 9B), its register; opened 2026-12-04 (state file, f477c1a2).
Status         Gate 0 DONE 2026-12-04 (branch r0580-gate0). Gate 1 DONE 2026-12-04 (Sonnet): specs/right_edge.txt rev. 1, docs/gate1/. Next: Gate 2 (Opus, blind).
               No question for Francesco at Gates 0 or 1. Dependency on R0579's B1 (the frame): specs/right_edge.txt section 1.
               Section 6 below is superseded by specs/right_edge.txt sections 2, 5, 7, 9.
Integrates     after R0579 (the visible area), serially (CONCURRENT_RELEASE_PROTOCOL rule 4).
Governing      Manifest v2.2; Roadmap v2.4; ADR-0037, ADR-0038, ADR-0039, ADR-0054, ADR-0066; reference/README.md.
Trigger        R0579's Gate 0, D3, his answer of 2026-12-04: "a: adotto come ipotesi (Recommended)" - the emulators'
               explanation of the right edge adopted as a recorded hypothesis, reopenable by a real-A500 test.

1. Purpose
   When a program's display window ends past the right end of a line (DIWSTOP's HSTOP > 453; State of the Art uses 455
   and 465), the picture continues after the line's wrap into the next line's colour clocks $00..$0E, before blanking at
   $0F. Today both the machine and the Frozen Reference close the window at the line's end, so the right strokes of State
   of the Art's pictures are cut. R0580 corrects Denise in both trees; R0579 presents the columns where the strokes land.

2. Scope
   In:  Denise's horizontal window as a flip-flop on Denise's own line counter; the vertical state of the tail; the sprite
        match on the same counter; the quiet run; the Frozen Reference's ninth correction (tag frozen-reference-r0580);
        State of the Art's golden regenerated and explained; ADR amendments (ADR-0037 A3, ADR-0038 A1, ADR-0039
        annotation and Consequence, ADR-0054 A2, ADR-0066 annotation); the tests that pin the old window, amended where
        they live; R0580's own tests.
   Out: presentation (R0579); blanking; NTSC long lines; a strobe bus slot (CC-24 not fired); the emulators' BPL1DAT gate;
        the free-running counter in lines 0-8; any Manifest change.

3. The mechanism (docs/gate0/research.txt 4; dependency_and_options.txt 2)
   c = 2 x hpos + (q >= 2) for hpos >= 1, 454 + (q >= 2) at hpos 0. The window flip-flop sets at c == HSTART, clears at
   c == HSTOP; periods before colour clock $0F take the previous line's latched vertical state; in_window = vertical &&
   flip-flop. Sprites start at c == their horizontal position. The flip-flop and the latches reset to 0.

4. Predicted effects (measured on the host at Gate 0)
   - golden/state_of_the_art: 8,832 of 12,800 F lines change (8,833 if the picture-end constant falls back to 30; specs 1.5) (frame hashes only; first field 243), 4 of 9 S lines, END.
     Every change lies in periods 0..59 of a row; nothing from period 64 on.
   - golden/capricorn_one, golden/workbench_13: unchanged. Spooky Town: unchanged.
   - The Oracle at epsilon = 0 between the corrected Reference and the corrected machine: PASS on State of the Art
     (scratch rendering of both trees).
   - Tests pinning the old window: four main Denise suites and three release suites (dependency_and_options.txt 4.3).
   - Cost: core 1 only, small; measured at Gate 3 and at the sitting.

5. Gates and models (decided once at Gate 0: ESCALATED)
   Gate 1 Sonnet; Gate 2 Opus (gate-architecture-review); Gate 3 Opus (gate-new-mechanism-implementation); Gate 4 Sonnet
   unless escalated by Gate 3's findings; Gate 5 Sonnet. Gate 0 ran on Opus 5.5 (rule 14 deviation, recorded).

6. Acceptance (to be written at Gate 1)
   - Both trees: the flip-flop rule pinned by unit tests (HSTOP 449, 454, 455, 465, 511; HSTART 0, 1, 2; a DIWSTOP write
     moving HSTOP; reset closed; the last window line's tail; sprites at 0, 1, 454, 455).
   - The golden of State of the Art regenerated, each changed field explained by band (periods 0..23 playfield,
     34..59 sprites), the other goldens bit-identical; any unexplained difference returns to Francesco.
   - The Oracle frames and audio PASS, epsilon = 0, on the acceptance set.
   - check_reference_frozen.sh "plus 9 correction(s)"; check_cck_structure.sh PASS (or a rule-L row).
   - The full verify on a clean clone: 0 FAIL.

7. Bare-metal target validation
   Francesco's alone: the board Oracle (H image) on State of the Art; a look at the right strokes on the F image after
   R0579. Never attempted or simulated by the session.

8. Unsettled (dependency_and_options.txt 6) and residual rows proposed (7)
   U-H the hypothesis itself (real A500), U-B blanking edge, U-N NTSC, U-S lines 0-8, U-D BPL1DAT gate, U-V vAmiga's vsync
   set, U-C collisions outside the window, U-A the counter's alignment, U-L the board cost.
