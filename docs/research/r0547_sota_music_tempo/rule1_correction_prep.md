# R0547 — preparing a Reference correction for R0507's rule 1 (2026-10-31)

This is a research record under Roadmap §6. It runs no Gates and changes nothing in `src/` or `reference/` on `main`. It **prepares** a proposal; it does not make one. The work was done by a delegated agent of the session (Opus 5.5) on a scratch clone of `main` `55c35e98`, in `/home/francesco/aminds-build/research-rule1/`.

## What the rule is

**Rule 1 (R0507's rule, alone; rule 2 is not part of this).** An IDLE entry of the blitter's per-word template advances the blit but does **not** claim the bus slot, so the 68000 may use that slot. There is one exception: a LINE pixel's D slot stays claimed even when SING suppresses the dot.

The patch applied to both trees is the R0507 hunk at `blt_tick`'s tail. It is in the scratch file `rule1_both.patch`: 11 lines in `src/machine/am_chipset.c` and the same 11 lines in `reference/src/machine/am_chipset.c`.

## 1. The primary sources (§6.4)

The admitted corpus is the AHRM, ADCD 2.1 HTML, at `/home/francesco/ahrm_adcd21/`.

**What C-BL1 rests on.** ADR-0036 D5, the "C-BL1 REVERSED" paragraph. C-BL1 reads: "every blit step, idle included, holds one obtained slot". Its convention row names as trigger a "hardware trace showing the CPU inside a blit's idle slots with BLTPRI = 1". The decision cites two sentences:

- **node002F** (DMACON, bit 10): "BLTPRI — Blitter DMA priority (over CPU micro) (also called "blitter nasty") (disables /BLS pin, preventing micro from stealing any bus cycles while blitter DMA is running)."
- **node012B**: "If DMAF_BLITHOG is a 1, the blitter will keep the bus for every available Chip memory cycle. This could potentially be every cycle (ROM and Fast memory are not typically Chip memory cycles)."

**What else the corpus says.**

- **node0127, Table 6-2.** It draws the idle entries as "-". Its caveats include "No fill." and "No competing bus activity.", and it warns: "This Table is only meant to be an illustration of the typical order of blitter cycles on the bus. Bus cycles are dynamically allocated based on blitter operating mode; competing bus activity from processor, bitplanes, and other DMA channels; and other factors. Amiga, Inc. does not guarantee the accuracy of or future adherence to this chart."
- **node012B, the nasty-off case.** "If DMAF_BLITHOG is a 0, the DMA manager will monitor the 68000 cycle requests. If the 68000 is unsatisfied for three consecutive memory cycles, the blitter will release the bus for one cycle."
- **node012A, Blitter Speed.** "The minimum blitter cycle is four ticks; the maximum is eight ticks. Use of the A register is always free. Use of the B register always adds two ticks to the blitter cycle. Use of either C or D is free, but use of both adds another two ticks." It also says these timings "ignore DMA contention". The idle ticks are therefore part of the blit's duration. The text does not say who owns the bus during them.
- **node0005**: "The custom chips use the memory bus during these free cycles". This is about the 68000's odd cycles, not the blitter's.

**Verdict: the HRM is ambiguous. It neither settles rule 1 nor forbids it.**

- No sentence in the corpus says whether a blitter cycle with no transfer occupies the bus.
- node012B says what the blitter **keeps** ("every available Chip memory cycle"), but not whether it requests a cycle in which it has nothing to move.
- node002F says what BLTPRI **disables**: the /BLS pin, through which the 68000 asks the blitter to release the bus. This is the release mechanism of the nasty-off case. It does not say that idle cycles belong to the blitter.

ADR-0036 read these sentences one way and R0507 read them the other way. Both readings are interpretations. The ADR's reading takes "preventing micro from stealing any bus cycles while blitter DMA is running" literally, so that no cycle at all is open to the micro during a nasty blit.

**The key point for the proposal.** *State of the Art*'s fills run under BLTPRI = 1 (R0507, line 58). So rule 1 has its effect only if it applies with BLTPRI = 1 as well, and that is exactly where node002F's literal wording is strongest against it.

A variant of rule 1 that applies only when BLTPRI = 0 would agree with node002F's wording, but it would not touch *State of the Art*'s fills. That variant was not tested.

**The LINE D exception.** No corpus sentence supports or contradicts it. The R0507 comment ("the write cycle happens; the dot does not") is a convention and would need its own row.

**Cross-checks, hypothesis-grade.** These are quoted from R0507's record (`R0507_Blitter_Idle_Cycles.md` lines 76-84). The two sources are not on this host and were not re-read.

- **WinUAE 5.0.0 `975a167c` `blitter.cpp:139`**: "Blitter Idle Cycle: cycles that are free cycles (available for CPU) and are not used by any other Agnus DMA channel. Blitter idle cycle is not 'used' by blitter, CPU can still use it normally if it needs the bus. same in both block and line modes."
- **vAmiga `7ae95310` `SlowBlitter.cpp:1105`**: an idle micro-step tests `busIsFree` and does not allocate the bus; the CPU takes it (`Agnus.cpp:489`).
- **Neither quotation conditions the rule on BLTPRI.**

## 2. Impact on the three acceptance titles

Method: host only, ROM and ADFs read in place, the oracle recipe of `oracle_cores.sh` (stages files, N = 12,800 / 12,000 / 6,000). The Reference with rule 1 (`refexport`) was compared with `golden/`, and the shipped machine with rule 1 (`refexport_new`) with the Reference with rule 1.

**The patch keeps the two machines equal.** With rule 1 in both trees, `oracle frames` and `oracle audio` give **VERDICT PASS, epsilon = 0, on all three titles**. The same patch applied to `src/machine` and `reference/src/machine` therefore keeps the shipped machine equal to the corrected Reference.

### Against `golden/` (today's Reference)

**First diverging field per title:**

| title | first frame difference | first audio difference |
|---|---|---|
| *State of the Art* | field 240 | field 240 |
| *Capricorn One* | field 219 | field 218 |
| *Workbench 1.3* | field 526 | field 386 |

**State of the Art:**

- **The whole demo runs earlier.**
  - The loader text screens arrive 50 fields early (1,529 against 1,579).
  - The `$04C000` part arrives 162 early (7,598 against 7,760).
  - The final part arrives 206 early (10,854 against 11,060).
  - The last frame change is 12,585 against 12,791.
- **The stage pictures change.** Four stage pictures of `golden/` (`dragon_faded_black`, `first_dancer_scene`, `pastel_scenes`, `part_04F000`) never appear in the rule-1 run. These scenes are animated, so a shift in timing gives different frames at every field. The comb in the hands scene goes away (R0507).
- **Fields with a line count other than 312/313** rise from 3,916 to 4,545. Whether that is good or bad was not judged.
- **Music against picture:** the music ends at field 12,562 and the end page arrives at 12,564, a gap of 2 fields. Today the gap is 158 fields (`findings_where_late.md`).

**Capricorn One:**

- **Identical up to the light scene.** The pictures of `title_light`, `dark`, `picture`, `light_scene` and `light_scene_end` are reached at the same fields.
- **From then on the picture runs 75 fields (1.5 s) earlier.** `first_red_scene` arrives at 8,925 against 9,000, `second_red_scene` at 11,243 against 11,318, and `end` at 11,825 against 11,900.
- **The pictures themselves stay the same.** 5,742 of the golden run's 5,751 distinct frames also appear in the rule-1 run.
- **The music moves too**, from field 218. Whether this title's music and picture fall out of step was not measured.
- **The R-CAPRI-LINE dash stays.** A scratch build with the same hunk, measured earlier on 2026-10-31, found it 726 times at column 776. It is a different defect (`docs/research/r_capri_line/findings.md`).

**Workbench 1.3:**

- **Boot timing barely moves.** The screen opens one field earlier (1,190 against 1,191). The desktop's last change is at field 3,274 against 3,271.
- **The quiescent desktop differs in one place.** The title bar reads **"887200 free memory" against "887144"**, 56 bytes more (56 pixels differ, x 480-501, y 45-51). Nothing else differs. The likely cause is that the free-memory figure is sampled at a slightly different moment of the boot. The cause was not traced.

### What `golden/` must change

All three titles' `F` lines, their `S` hashes, and the `END` totals:

- *State of the Art*: `c386ee16…` → `a24f1cbf…`
- *Capricorn One*: `9a15a595…` → `15b04598…`
- *Workbench 1.3*: `04e0ce16…` → `e1ce9bfd…`

*State of the Art*'s stage fields themselves would need re-anchoring, because four stage pictures no longer occur.

## 3. The test fallout

The run was a full build of the clone with rule 1 in both trees, then `ctest -j4` (291 registered, 281 run, about 50 minutes; log at `/home/francesco/aminds-build/research-rule1/ctest.log`).

**Assertions of C-BL1 itself (they must be re-derived):**

- **`test_blitter`: 4 checks fail.**
  - BLTPRI = 1: the 68000 "is denied for the blit's WHOLE remaining span … the blit's own seven slots", and the trace "records seven thefts … every one of the blit's seven slots, idle included (C-BL1), is a held slot".
  - BLTPRI = 0: the "three colour clocks … $41 is the blit's idle slot, held" case, and the "three thefts" record.
- **`test_blitter_nasty_unit`: 8 checks fail.** These are cases 1, 2, 4 and 5 of ADR-0036 A2's nasty-off release rule. All of them assume the blit holds its idle slot $41/$43. In case 5 (BLTPRI = 1, "no release at all … the 68000 waits for the blit's whole span") the 68000 now gets the idle slots.

**Guards that pin the machine tree (expected to fail; they move with the correction):**

- **`reference_recipe_check`.** RB4 (`check_reference_frozen.sh` stage 1, because `reference/` differs from base plus the corrections) and RB5.
- **`smp_barrier_check`.** B12: `src/machine` and `reference` differ from the base.
- **`cores_off_preprocessed_identity` and `cores_structure_check`.** CS7: the OFF preprocessing of `am_chipset.c` differs from `09558f1d`'s.

**Timing tests that failed while other tests ran in parallel:**

- **`smp_barrier_unit`** (T10/T11: a worker was dead at the window) and **`cores_wake_lat`** (the latency test that also failed once under load at R0546's freeze). **Both PASS when re-run alone on a quiet host.**
- **`cores_live` (`full`)** reached ctest's 1,800 s timeout under `-j4`. It was not re-run.

**Mutant runners:**

- **`r0543_default_flip_mutants`** fails its baseline gate ("the unmutated copy fails check_smp_barrier.sh: ['B12']"), which is a pin.
- **`cores_mutants`** failed after 674 s. Its log was overwritten before it was read; it is probably the same baseline gate (CS7/B12), but that is not confirmed.

**Totals:** 281 tests run, 270 pass and 11 fail, as classified above; 10 are disabled. The only failures in the machine's behaviour are the two blitter suites, and they are C-BL1's own assertions.

**Not run here:**

- the custom `verify` scripts outside ctest;
- the bus-trace sequences compared with node0127;
- the two Denise golden traces;
- the board baselines.

From R0507's record, the bus-trace sequences and the Denise golden traces assert C-BL1 per colour clock and are expected to move. Every board baseline of the shipped machine moves as well (the H images' board Oracle, `bench_images` tables, R0544's speedup baselines), as it did at R0506.

## 4. The procedure, as it would apply

The procedure is in `reference/README.md` §"The procedure": base plus patch, Francesco R0530, ADR-0023 Amendment A1. The precedents are R0530 and R0531.

1. **A Reference-correcting release.** Numbered at Gate 0. It needs an ADR-0036 amendment: C-BL1 re-decided, D5's paragraph annotated, the "Idle slots leave the bus open" alternative withdrawn, and a new convention row for the LINE D exception. Its tests would be rewritten where they live (`test_blitter.c`, `test_blitter_nasty_unit`, the R0496 cases).
   - **Decision for Francesco: does rule 1 apply under BLTPRI = 1?** It must, for any effect on *State of the Art*. That application is read against node002F's literal wording.
2. **`reference/corrections/R05xx_blitter_idle.patch`.** One new patch, a unified diff against the named commit `8aa205e5` (paths `a/src/machine/am_chipset.c`). It must apply strictly after R0530 and R0531 (`git apply --check`, no fuzz).
3. **Make `reference/src/machine` equal the result.** Regenerate `MANIFEST.sha256`, add the README row (patch, sha256, release), and create a new tag `frozen-reference-r05xx`. The older tags (`frozen-reference`, `-r0530`, `-r0531`) stay.
4. **The same hunk in `src/machine/am_chipset.c`.** This is the shipped machine. The Oracle is re-run at epsilon = 0 against the corrected Reference; it already gives PASS on the scratch clone.
5. **Regenerate and compare `golden/`.** Section 2 names the differences: all three titles, `F`/`S`/`END`. *State of the Art*'s stage fields are re-anchored.
6. **Re-cut the pins that hold the machine tree.** These are B12, the OFF-preprocessing pins (`09558f1d` → new) and `reference_recipe_check`'s identity output. Each old pin is recorded where it moves, as R0546's freeze did.
7. **A board sitting on the three titles** (Francesco's alone). It reads the new shipped image, the H-image board Oracle and his statement. He would check in particular *State of the Art*'s music against the dancer, the hands scene, and the Workbench title bar.

## 5. Risks

- **No primary source.** The correction would rest on hypothesis-grade cross-checks (WinUAE, vAmiga, Amiberry cycle-exact timing) and on one video of unread provenance. R-BL-IDLE's own trigger asks for "a primary statement … or an observation on original hardware".
- **The video's provenance matters.** A video with no comb is what real hardware *or* a non-cycle-exact emulator would show (R0507: vAmiga and non-cycle-exact Amiberry are the faster machines).
- **Amiberry is internally mixed.** In cycle-exact mode it shows the comb and also ends with the music. Rule 1 removes the comb. So rule 1 alone does not reproduce Amiberry; WinUAE, its base, carries more differences than this one.
- **The earlier ACA500+ video** was read in October as "music ends a few moments before the end page". That reading stands against rule 1, with the accelerator caveat.
- **BLTPRI = 1.** Applying rule 1 under BLTPRI = 1 contradicts the reading ADR-0036 ratified from node002F.
- **The other two titles move.**
  - *Capricorn One* runs 1.5 s earlier from field 9,000, with no external measurement to say which timing is right.
  - Workbench's free-memory figure changes.
  - These are consequences that cannot be judged now.
- **The size of the fallout.** A golden re-baseline on three titles, every board baseline, and the blitter suites. Only C-BL1 changes; C-BL19 (rule 2) stays.
