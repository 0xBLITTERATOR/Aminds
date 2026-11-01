# R0549 — the plan of the base-plus-patch correction (draft, for ratification with A3)

This plan is non-normative. It governs nothing until Francesco ratifies ADR-0036 Amendment A3 (`adr_0036_a3.md`). The procedure is `reference/README.md` "The procedure" (ADR-0023 Amendment A1, Francesco, R0530). The precedents are R0530 (`frozen-reference-r0530`) and R0531 (`frozen-reference-r0531`).

## The hunk

R0547's scratch hunk, which is R0507's rule 1 alone, sits at `blt_tick`'s tail in both trees:

```
-    chipset->blt_claimed = 1u;
-    blt_step(chipset, storage, changed);
+    {
+        int line_d = ((chipset->blt_con1 & BLT_LINE) != 0u) && (chipset->blt_seq_pos == 3u);
+
+        blt_step(chipset, storage, changed);
+        chipset->blt_claimed = (uint8_t)((chipset->blt_step_kind != (uint8_t)AM_CHIPSET_BLT_STEP_IDLE || line_d) ? 1u : 0u);
+    }
```

The scratch comment ("R0547 RESEARCH (not ratified)") is replaced at Gate 3 by a comment citing A3, D5-A3.1 and C-BL24. If Francesco answers Q2 "no LINE D exception", `line_d` goes and the condition is `blt_step_kind != IDLE`.

**Gate 3 must first confirm one thing:** that `blt_seq_pos` names the entry being executed **before** `blt_step` advances it. The scratch form reads it before the call, and that order is the claim. The check is a test case: a SING-suppressed LINE pixel's D slot is held. The test is written before the code.

## Steps (Gate 3 unless stated)

1. **The machine.** The hunk goes in `src/machine/am_chipset.c` `blt_tick`. Nothing else in `src/machine`, `include/` or `src/hal` changes. *(Amended after the blind Gate 2, N2: `include/aminds/am_chipset.h` in the machine tree gained comment annotations, kept so that its description of `blt_step_kind` stays true; comments only. The Reference's header keeps the old wording, disclosed in A3.6.)*
2. **The Reference patch.** Add `reference/corrections/R0549_blitter_idle.patch`, one unified diff against the named commit `8aa205e5` (paths `a/src/machine/am_chipset.c`). Check it strictly: a clean extract of `8aa205e5`, `git apply --check` and `git apply` of R0530, then R0531, then R0549, with no fuzz. The patch is built **against the base**, so its context lines are the base's at `blt_tick`. Gate 3 confirms that R0530 and R0531 do not touch those lines. R0530 changes `am_chipset.c` too, but at the CIA level latch, so this is expected to hold and must still be checked.
3. **`reference/`.** Make `reference/src/machine/am_chipset.c` equal the result. Regenerate `MANIFEST.sha256`, with every file plus one line per patch. Add the README row: patch, sha256, release R0549 (ADR-0036 A3), tag `frozen-reference-r0549`. **The tag `frozen-reference-r0549`** is made at the freeze. `frozen-reference`, `-r0530` and `-r0531` stay.
4. **The tests, re-derived where they live** (Manifest §6.5; each amended assertion annotated "R0549 / ADR-0036 A3"):
   - `tests/machine/test_blitter.c`.
     - The BLTPRI = 1 case ("denied for the blit's WHOLE remaining span", "seven thefts … idle included") becomes the thefts of the blit's **moving** entries only, with the 68000 admitted to the idle ones.
     - The BLTPRI = 0 "$41 is the blit's idle slot, held" case and its "three thefts" record are re-derived the same way.
     - Table 6-2's step-kind sequences against node0127 are unchanged: they assert the template, not the claim. Gate 3 confirms this by running them.
   - `releases/R0496_Blitter_Nasty_Unit/tests/host/test_blitter_nasty_unit.c`. Cases 1, 2, 4 and 5 assume the idle slot $41/$43 is held. Re-derived: the A2 count over refusals is unchanged, and the slots that are refused change.
   - **New cases in R0549's own `tests/host/`**, following the "new tests in the release's own folder" rule:
     - (i) The 68000 obtains an idle entry's slot under BLTPRI = 1 and under BLTPRI = 0.
     - (ii) A blit's duration is the same with and without a CPU taking its idle slots (D5-A3.3).
     - (iii) The LINE D slot of a SING-suppressed pixel is held (C-BL24), or not held, as Q2 decides.
     - (iv) A, B, C, D and the flush still claim.
     - (v) A mutant that claims idle entries again (C-BL1 restored) fails (i), and a mutant that releases moving entries fails (iv).
   - **The Denise golden traces** (`tests/machine/test_denise_trace.c`, `test_denise_quiescence.c`): run them. If they move, the movement is named and re-derived. If they do not, that is recorded.
5. **`golden/`, regenerate and compare** (README step 6). Re-export the three titles with the corrected Reference into a scratch directory, compare the `F` lines, and change committed files only where they differ. Each difference is named: by R0547, all three titles' `F`, `S` and `END` lines move.
   - Expected `END` values: *State of the Art* `c386ee16…` → `a24f1cbf…`, *Capricorn One* `9a15a595…` → `15b04598…`, *Workbench 1.3* `04e0ce16…` → `e1ce9bfd…`. These are R0547's scratch values; Gate 3 regenerates them and does not copy them.
   - *State of the Art*'s four stage pictures that no longer occur (`dragon_faded_black`, `first_dancer_scene`, `pastel_scenes`, `part_04F000`) are re-anchored to new fields, with the stage files' own recipe.
6. **The Oracle at epsilon = 0.** Run R0541's `oracle_cores.sh` (frames and audio) on the three titles: the shipped machine against the corrected Reference. On R0547's scratch clone it already gives PASS.
7. **The pins that hold the machine tree, re-cut** (each previous value recorded where it moves, as R0546's freeze did):
   - `tests/check_reference_frozen.sh` / `reference_recipe_check` (RB4 and RB5: the corrected tree and the new correction row);
   - `tests/check_smp_barrier.sh` B12;
   - the OFF-preprocessing pin of `am_chipset.c` (`cores_off_preprocessed_identity`, `cores_structure_check` CS7, `09558f1d` → new);
   - the baselines of `r0543_default_flip_mutants` and `cores_mutants` that read those pins.
   - **A blast-radius sweep** (Family A corollary b): grep the repository for `09558f1d`, the B12 hash, the three old `END` values and `frozen-reference-r0531`, and give every hit a disposition.
8. **`verify` green** on a clean clone. The timing tests (`smp_barrier_unit`, `cores_wake_lat`, `cores_live`) run with nothing else running: they failed under `-j4` in R0547's scratch run and passed alone.
9. **Board images and baselines.**
   - Every board baseline of the shipped machine moves: the H images' board Oracle, the `bench_images` tables, R0544's speedup baselines. The shipped image is rebuilt (`AMINDS_FLIP_CORE` and `AMINDS_FLIP_CUT` default ON, R0546) into `/home/francesco/aminds-target-images/` with `SHA256SUMS`, together with the H images of the board Oracle for the sitting.
   - Build trees go under `/home/francesco/aminds-build/r0549-<set>/`.
10. **Gate 4, the board sitting (Francesco alone).** The shipped image runs on the three titles, plus the H images for the board Oracle. What he is asked to look at:
    - *State of the Art*: the hands scene (comb or not); whether the music ends with the dancer; the two text screens with a stopwatch, if he wishes.
    - *Capricorn One*: whether it looks as usual. It runs 1.5 s earlier from the first red scene, which he will not see without a stopwatch, and the dash stays.
    - *Workbench 1.3*: the title bar's free memory (887200 expected); the write test as usual.
    - On every title: tearing, stutter and lag as at R0546.
11. **Gate 5, the freeze.**
    - A3 is applied to `docs/adr/0036-blitter.md`, with the superseded sentences annotated.
    - R-BL-IDLE's rule-1 half is closed in `FROZEN_REFERENCE_MILESTONE_STATE.md`; its rule-2 half (C-BL19) stays held.
    - R-SOTA-MUSIC-END is closed in the active register.
    - The tag `frozen-reference-r0549` is created, the branch is merged to `main`, and the shipped image goes in the delivery directory.

## What does not change

- `include/` (code; its comments, see step 1's note), `tools/` and `third_party/`.
- Every HAL file.
- C-BL19 (rule 2) and C-BL2/C-BL22 (A2's release rule, whose count is over refusals).
- The display, Copper, sprite and disk models.
- The R-CAPRI-LINE dash. It is a separate defect (BPLCON1, ADR-0037 D3), with its own decision.
