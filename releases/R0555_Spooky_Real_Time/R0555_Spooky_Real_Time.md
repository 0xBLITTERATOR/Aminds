# R0555 — Spooky Town in real time, always

**Status: FROZEN 2026-11-14** (`docs/gate5_freeze.md`; his words *"R0555: Q1 a, Q2 a; R0557 SOTA a"*): the board Oracle PASS; the three titles as usual; *Spooky Town* much improved but rule L not met (R-SPEED-SPOOKY to R0558); merged to `main`; shipped image `kernel8-r0555-shipped.img`.

**Earlier status:** Status: ADR-0085 Amendment A1 RATIFIED by Francesco 2026-11-10: *"R0555 A1: ratifico"*** (`docs/adr_0085_a1.md`: D4.9's sink-change
exception; `pulled` stored when the pull completes - G3-F1 and G3-F2 decided, his "D1 a; D2 a"); A1 implemented on `r0555-gate3`
(`c0af293d`) and re-verified (`docs/gate3_implementation_notes.md` section 13: the mutants 22 of 22, the Oracle at epsilon = 0 on the four
titles, the counters within bounds, verify on a clean clone of `3ceb4efd` EXIT 0); the Gate 4 board images built from `3ceb4efd`
(`docs/gate3_evidence/a1_board_images_3ceb4efd.txt`). **Gate 4 next: the board sitting is Francesco's alone.**

**Earlier status: Gate 3 DONE on the host (2026-11-10, Opus, branch `r0555-gate3`; `docs/gate3_implementation_notes.md`, `docs/gate3_evidence/`):**
the specification `specs/denise_behind_by_the_queue.md`, the tests (tests first), ADR-0085 D1-D12 implemented, the frozen tests a ratified
rule changed amended where they live, the mutants (R0555's 20 of 21 - M13 not killed, finding G3-F2; R0541's 26 of 26; R0528's 7 of 7), the
Oracle at epsilon = 0 on the three titles and *Spooky Town* with the goldens equal, the counters within D4.7's and D4.8's bounds (the longest
step 194 lines), the board images built in scratch (nothing sat). Two findings for Francesco (G3-F1, G3-F2). **Gate 4 next: the board
sitting is Francesco's alone.** His goal for it, verbatim: *"ok l'obiettivo è spooky a ratio=100 su ogni frame"*.

**Earlier status: RATIFIED by Francesco 2026-11-09: *"R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a, Q6 a"*** (`docs/domande_ratifica.md`: Manifest v2.2 and ADR-0085 ratified; the forced-wait pair valid if `fqw > 0`; the no-flip-core fallback recorded; Gate 3 on Opus; R0556 first, then Gate 3 on the integrated tree). **Gate 3 next, after R0556 freezes.** *(Before: Gate 2 PASSED WITH CONDITIONS at attempt 5 (2026-11-08), the conditions applied (ADR-0085 revision 5.1).)* Attempts 1-4 failed (`docs/gate2_review_attempt1-4.md`); his decision on attempt 1's B1, verbatim: *"R0555, B1: (b)"*. *(Before: Gate 1 revision 2 WRITTEN (2026-11-08), after Gate 2 attempt 1 FAILED** (`docs/gate2_review_attempt1.md`: B1-B6); his decision on B1, verbatim: *"R0555, B1: (b)"*. Gate 2 attempt 2 (blind, Opus) next. His word to start Gate 1, verbatim: *"ok"*. The drafts:)*
- `Aminds_Development_Manifest_v2.2.md` (RATIFIED 2026-11-09; §13.5, §17.3, §17.6) with `docs/manifest_v2_2_covering_note.md`;
- `docs/adr/0085-denise-behind-by-the-queue.md` (RATIFIED 2026-11-09).

The research sittings are read (F9-F13). **F13, his decision, verbatim:** *"ok la accetto come differnza dichiarata"*: *Capricorn One*'s residual `cdrop` is a disclosed difference (ADR-0085 Q2, option (a) in its own words); at Gate 4 his eye decides. Nothing in `src/` changes before his ratification. The Italian question page follows Gate 2.

**Earlier status (superseded):** Gate 0 OPEN (2026-11-08), research; his decision on F7, verbatim: *"R0555: a"*. Path (a): remove the field-end wait as well as the per-line wait. Denise runs up to the pool's depth behind, and core 0 waits only on a full pool. First a host prototype for exactness (F8), then a research sitting on the board, so that the gain is measured, not only simulated. Then the Manifest amendment and the ADRs go to him for ratification, before any `src/` change. A second release for the margin follows if needed (his Q1 c).

**Before his decision:** the direction was back to him. F7 (`docs/research/r0555_spooky_rt/gate0_findings.md`): F6's cause was wrong. The about 10 k a line is Denise's idle time, forced by the field-end wait (ADR-0080 D7.4), not an overhead outside the busy bracket. A host line profile scaled to the board's levels reproduces both board readings within 2.6 %. With no field-end wait and no per-line wait, the worst window is simulated at 91.6-95.1 % of B; with today's schedule, Denise must be about 15 % faster. His "sì, Denise più veloce" answered F6, so the choice is put to him again.

**Earlier status (superseded by F7):** Gate 0 OPEN again (2026-11-08), redirected. His words, verbatim, after the research sitting refuted the field-granular path (`docs/research/r0555_spooky_rt/gate0_findings.md` F6): *"R0555: sì, Denise più veloce."* The release is now: Denise's elapsed time per line on the board from about 102 k cycles to at most 0.95 B = 91.6 k (Q2 a stands), starting with a board split of where the cycles go: the about 10 k a line outside the K instrument's busy bracket, and `D_1`'s phases. The field-granular Denise is withdrawn: exact, but no measured gain (F6), so no Manifest change is proposed.

**Earlier status:** Gate 0 DONE (2026-11-08); his scope decision, verbatim: *"R0555: Q1 c; Q2 a."* Gate 1 OPEN** (the Manifest amendment and the ADR for a field-granular Denise).

**His decision.** Q1 (c): first a field-granular Denise (this release: Manifest §17.3 and ADR-0066, ADR-0068 and ADR-0080 amended); then a second release for the margin. Q2 (a): the target is 0.95 B in the worst *Spooky Town* window, so the second release is owed (compiler flags, SIMD or the board split's finding). Gate 0's findings: `docs/research/r0555_spooky_rt/gate0_findings.md` (F1: no title in scope reads CLXDAT; F2: modelled worst window 95.4 % of B; F3: what changes). The question: `docs_q_scope_it.md`.

**Previous status:** Gate 0 OPEN (2026-11-08), research. Base: R0553's branch (`r0553-gate3`, `a9fb7bb9`). R0553 is not frozen yet, so this release depends on it and integrates after its freeze (`CONCURRENT_RELEASE_PROTOCOL.md`, dependency gating).

**Milestone.** *SIMD Paths* (`SIMD_PATHS_MILESTONE_STATE.md`).

**Model.** Opus 5.5, the session in force (rule 14 deviation; the default is Sonnet).

## What opens it

His words, verbatim, 2026-11-08, after R0553's sitting (`releases/R0553_Denise_Replay/docs/gate4_sitting_reading.md`): *"2. Volgio che Spooky Town hirasse la 100% sempre"*.

- The "2." answers the second decision put to him: what comes next for *Spooky Town*.
- He had reported, at the same sitting: *"ci sono crepittii e sdisturbi in corrispondeza di ratio diversa da 100."*

## The target, made measurable (proposed here; his to confirm with the scope question)

1. **On the K image** (R0542's instrument, R0552's reader `k_spooky_reading.py`), *Spooky Town* to t = 380: `T_P <= B` (96,450 cycles) in **every** valid window, with `throttled` = 0. This is R-SPEED-SPOOKY's own closing rule (ADR-0042 A1.6).
2. **On the shipped image**, *Spooky Town* to t = 360: `ratio=100` in every status window, and his ear: no crackles.
3. **A margin.** The bar is a bar, not a target. The design aims at `T_P` <= 0.95 B in the worst window, so that a day-to-day spread (R0546's S–P check reads a few per cent) does not put a window back over.

## What R0553's sitting already says (the starting point)

- **19 of 70 valid windows** still read `T_P > B`: t = 35-40, 145-150, 190-195, 225-235 and 300-345. The worst is 102,149 (105.9 %).
- **In all of them Denise is the cause, indirectly.**
  - `D_1` is 85-92 k, so under B, but core 0 waits for her: `W_P` / `T_P` is 16-23 %, and `T_P ≈ D_1 + 9-10 k`.
  - Core 0's own work `O_P` is 77-79 k, under B.
- **None of these windows is a sprite stretch.** R0553's predicate does not act there, and `D_1` fell only 6-8 %, from the collision walk.
- **Finding G4-1:** the host's collision gain did not appear on the board (*Capricorn One* heavy: host −36.5 %, board −4.5 %). **Host shares of Denise's work cannot be taken as the board's.**

**So the arithmetic of the target is** [inferred from the rows, to be confirmed]:
- with `T_P ≈ D_1 + 9-10 k`, `T_P <= 0.95 B` needs `D_1` <= about 82 k in those windows, about −10 % from 92 k;
- or a smaller hand-off;
- or both.

## Gate 0's questions

1. **Where do the 85-92 k cycles of `D_1` go on the board**, in those windows? The parts are planar-to-pixel (`den_shift_cck`), colour (`den_colour`/palette), collision, the emit and the record's application. This needs a board split, not a host split (G4-1). The candidate instrument is `AMINDS_ENGINE_PROFILE` (R0537's line profile); its use with the cores schedule must be checked.
2. **What is the 9-10 k between `D_1` and `T_P`?** Core 0 waits at the merge for the replay of the line before. Can that wait shrink within ADR-0080 and Manifest §17.3 (Denise one line behind, her collision bits into barrier N+1)?
3. **Which paths reach the target**, measured on the host and then on the board:
   - NEON in planar-to-pixel and palette (the milestone's named path; R0553 Gate 0 measured 15-27 % of the replay on the host);
   - the collision path as the board sees it;
   - anything the board split finds.
4. **What it costs:**
   - every path keeps the Oracle at epsilon = 0;
   - SIMD in the image lifts the FP/SIMD scan's rule for that unit (R-FLIP-SCAN);
   - that is an ADR and his decision (§6.3).

## Plan

1. **Host:** profile R0553's machine on *Spooky Town*'s 19 windows (the counts and the time per phase).
2. **Board:** a split image (engine profile, if it runs with the cores) and one short sitting on *Spooky Town*. The table kernel / nome log / esito da verificare comes first, as always.
3. **The candidates, prototyped on the host** with the Oracle at epsilon = 0, then the figures.
4. **The scope question to him** in Italian, then the ADR, the blind Gate 2 and his ratification, before any code in `src/`.
