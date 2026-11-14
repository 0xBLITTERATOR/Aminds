# R0557 — Gate 3 implementation notes (2026-11-10)

**Model in force: Sonnet 5.5** (`claude-sonnet-5-5`), the Gate Model Policy default, no escalation, as the Release Document states. Run as a general session under the coordinator's brief; **no deviation from the policy**.

**Bounds:** ADR-0028 Amendment A1 (RATIFIED 2026-11-10, "R0557: S1a a, S1b a, S1c a, S2 a, S3" then "S3 b"), `specs/test_sprite_control_line.md`, the Release Document's "What Gate 3 owes for Q2 a". **Branch** `r0557-gate3` (cut from `r0555-gate3`, R0555 not yet frozen), worktree `/home/francesco/aminds-build/r0557-g3-wt`; build trees and scratch under `/home/francesco/aminds-build/r0557-g3-*` and `/home/francesco/aminds-build/r0557-research/`; TMPDIR `/home/francesco/aminds-build/r0557-g3-tmp`.

**Commits:** `eaa4c4a6` (1) the test first; `be2fe931` (2) the code, the Reference patch, the amended frozen tests, the guards and pins; `f2cf124b` (3) the mutant runner and the Oracle script; `bcfeadc7` (4) the two goldens, **revertible alone** (the two `profile_host.txt` files came with the notes commit); `0cf39ee5`, `d61da6d1` evidence and notes; `a6eba8bf`, `3ee4ffae` the verify-echo fixes (section 9); then these notes' final commit; the follow-up of 2026-11-10 (stage anchors `9367127b`, the lag trace, the music, the band) after it. Nothing is tagged, merged or built for the board.

## 1. Order of work, tests first

1. **The test** (`tests/host/test_sprite_ctrl_line.c`, one source built twice: `test_sprite_ctrl_line` against `aminds_machine`, `_ref` against `aminds_reference`, a tree shim and its own copy of the helpers, as the spec says). T1-T13 plus the NTSC case. **On the unchanged trees: 61 checks, 18 FAIL in each tree, the same 18** (`gate3_evidence/tests_first_machine.txt`, `tests_first_reference.txt`): T1 (two), T2, T3, T4, T5a, T5b, T5c, T6a, T6b, T6c, T8 (two), T9, T11 (the lines 0-19 case), T12 (two), T13 (two). **Pass on the unchanged tree, as the spec says:** T7 (line 0), T10 (the DMACON corner, characterisation), T11's "the pair is read on line 20" (it holds under the old rule too: the pair read on line 1 is still in the channel). My commit message for (1) says 17; the count is 18 (T8 has two checks).
2. **The code** (`be2fe931`): after it **61 checks, 0 failures in both trees**. The Reference by base plus patch (section 3).
3. **The frozen tests that pin line 1** (section 4): **29 and 3 exactly as the ADR measured**, plus **3 more in R0496's test** that the ADR did not name (found by ctest).
4. The Q2 a run-down (section 5), the goldens (section 6), the Oracle (section 7), the mutants (section 8), `verify` (section 9).

## 2. The machine

`src/machine/am_chipset.c`: the two constants `AM_CHIPSET_SPR_CTRL_LINE_PAL = 25u` and `AM_CHIPSET_SPR_CTRL_LINE_NTSC = 20u` after `AM_CHIPSET_SPR_SLOT_LAST`, with a comment that states the evidence class (node0169's numbers; the "at the interval's end and not after it" part a convention, hypothesis-grade) and the trigger; and **one early return** in `spr_tick` between the slot-owner test and the `can_fetch` assignment, as the ADR's literal edit:
`if (timing->vpos < ((timing->standard == AM_TIMING_STANDARD_PAL) ? AM_CHIPSET_SPR_CTRL_LINE_PAL : AM_CHIPSET_SPR_CTRL_LINE_NTSC)) { return; }`.
The comment sweep follows D-A1.2: the `spr_tick` header, the CC-21 paragraph (now "CC-21 REV 2", with "Was:" annotations: clause (2) rewritten, the "suppression, not an early return" paragraph replaced, the node02D2 demonstration restated), the worked check (line 25), `can_fetch`'s comment (its `vpos != 0u` term is **kept, dead** by the early return: Smallest Correct Change), and the "slot is spent" comment. `:4703`'s "CC-21's demonstration" and `:8147`'s reset sentence stay true (the reset stays at line 1). No other code, no header.

## 3. The Reference (base plus patch, ADR-0023 A1)

- `reference/corrections/R0557_sprite_control_line.patch`, sha256 **`e58ffb3a45cf45228ff6d7f863f30fb082cfdd7027ee9b3805cd545e9ab5f90d`**, one file, **7 hunks**, cut against the named commit `8aa205e5` plus R0530, R0531, R0549, R0551 and R0556 by applying the **same edit script** to a scratch extract of that sequence (the spr_tick region of the two trees is textually identical, checked by `diff`) and taking `git diff --no-index` with `a/src/machine/am_chipset.c` paths.
- It applies strictly in the sequential application (`git apply --check` / `git apply`; GNU `patch -p1 --fuzz=0`, no `.orig`/`.rej`), and **also to the named commit alone, with an offset** (its hunks are in `spr_tick`'s region, which no earlier patch touched), like R0549's and R0551's and unlike R0556's.
- `reference/src/machine/am_chipset.c` equals the result; `MANIFEST.sha256` regenerated (34 files); README row added (the tag **`frozen-reference-r0557` named for Gate 5, not created**). `check_reference_frozen.sh`: "plus 6 correction(s) ... (34 listed files)".
- No state is added in either tree, so no `sizeof` moves (R-REF-IMG-SIZE neither helped nor hurt).

## 4. Amended where they live, and the pins

| what | where | change |
|---|---|---|
| **29 checks** (the control pair at line 1, the line-1 slot checks, group 6's CC-21 clauses, the node02D2 demonstration across two engines, the window-denial corners, the null sprite, the DMACON line-0 case) | `tests/machine/test_sprite_dma.c` | a `CTRL_LINE 25u` with the `[R0557 / ADR-0028 A1 ...]` note; each `drive_to(..., 1u, ...)` that observes the first pair now observes it at `CTRL_LINE` (10 sites), the gate-resume case drives to `CTRL_LINE` and the line after, group 6 gains a check of line 24 (pointer unchanged, FETCH_CONTROL) before the pair at `CTRL_LINE`, and the "DMACON := $FFFF on line 0" check asserts `moved == 0` (**was `moved > 0`**: under rev 2 not even a state moves on line 0); message texts annotated "Was: line 1". The 0 -> 1 reset checks (which stay at line 1) are untouched |
| **3 checks** | `tests/machine/test_blitter.c` (case (c), `:1532-1544`) | the wait loop reads `vpos < 25u` (was `== 0u`) |
| **3 checks, not named by the ADR** | `releases/R0496_Blitter_Nasty_Unit/tests/host/test_blitter_nasty_unit.c`, case 3 ("the released slot must be OPEN: a sprite owns $15") | the same wait: `vpos < 25u`. **A finding of the ADR's measured list** (the reviewer ran `test_sprite_dma` and `test_blitter` only): found by ctest, classed as a line-1 pin, amended where it lives |
| R0531's, R0549's, R0551's, R0556's guards | their `check_reference_correction_r05xx.sh` | "plus 6 correction", and each "base + the patches" fact applies R0557's patch too |
| **T-REFGUARD (new)** | `tests/host/check_reference_correction_r0557.sh`, in `verify` | R0556's harness extended to the sixth patch: 19 checks PASS (every tamper fails; strict application refused on an altered context line; GNU patch clean; applies also to the named commit alone) |
| **CS7** | `releases/R0541_Denise_Core1/tests/host/off_preprocessed_identity.sh` | R0557's declared hunk (`tests/host/declared/src__machine__am_chipset.c.patch`), cut against `09558f1d` plus every earlier declared hunk, applied last; PASS |
| **B12** | `tests/check_smp_barrier.sh` | `R0549_PINS`: the machine's `am_chipset.c` `296634be…` → `7743b495…`, the Reference's `33a401ec…` → `c20e1b16…`, the manifest `df5cc79a…` → `01d8831e…`, the README `f035648a…` → `06ff0285…`, the new patch added. B12 PASS |
| **RB4/RB5** | `releases/R0540_Cores_Allocation/tests/target/reference_identity.out` | regenerated by `--identity-only`: `patches=…,7f06f2bc` → `…,7f06f2bc,e58ffb3a`, 33 → 34 files |
| CMake | `CMakeLists.txt` | `test_sprite_ctrl_line` and `_ref` (ctest and `verify`), T-REFGUARD in `verify` |

Other ctest results on the branch (one full `ctest -j3`, 306 tests): **four failures, none a rule change except the one amended above:** `blitter_nasty_unit` (amended, now passes); `smp_barrier_unit` (T10, T11 of the board-capture grammar; **fails identically in R0555's build tree** `r0555-g3-build`, so not this release's; `verify`'s own run decides); `cores_wake_lat` (a timing measure, the host was loaded by my runs); `r0542_bf_e2e` (a **stale build identity**: the test binary carried `eaa4c4a6…-dirty` while the exporters had been rebuilt; passes on R0555's tree, rerun after the full rebuild).

## 5. The Q2 a run-down (the binding duty) — `gate3_evidence/q2a_rundown.txt`

**Capricorn One: identical** (12,000 F lines, 0 differ). **Workbench 1.3: 17 F lines** (16 audio sample-count swaps between neighbouring fields, from 530; 1 frame, field 3188: 18 pixels of one raster line). **State of the Art: 11,032 F lines** (frame hashes differ in 9,771 fields from 238, audio hashes in 10,987 from 244). The method: scratch variants of the Reference (instrument patches in `tests/host/q2a/instrument/`) that keep the header read at line 25 and change only who sees the sprite slots claimed, and traces of the first differing 68000 access.

- **Workbench 1.3 — the claim pattern.** The variant that claims line 1's slots as the old rule and not line 25's (V1) **reproduces the golden exactly** (0 differing lines); the header read changes nothing. Neither the 68000 alone nor the blitter alone (V3, V4) reproduces it. **The first differing 68000 grant: field 521, line 1**: the vertical-blank interrupt routine's instruction fetch at `$C01E52` is granted at hpos `$17` (sprite 0's slot B, now open) where the old rule granted `$18`; the shift reaches an observable nine fields later. The sample-count swaps are an attribution of the tap at the field boundary (the pair sums are unchanged); field 3188's one line is a draw-against-beam race.
- **State of the Art — three causes.** (a) **Field 238's 32 x 139 strip is a header read from a pointer that changed after line 1** (candidate cause 3): sprite DMA is first enabled at line 92 of field 237; in field 238 the old rule reads channels 1-7 through a stale pointer (`$00484`, a header that makes a tall sprite drawing from memory) where the new rule reads, at line 25, the pointer the program has written meanwhile (all eight at `$3FEAC`, a null header). The old frame has a noisy black column; the new frame is clean. (b) The audio shift and the pairs of frame/audio hash swaps are the same boundary attribution, from the 68000's grants: **first differing grant, field 238, line 1**: the 68000, running chip-resident code while the Copper holds the even slots, was starved from hpos `$17` to `$39` by the old rule's odd sprite slots and is served at `$19` by the new. (c) **From field 2156 the demo's own frames are one to three fields late**: new field f equals old field f-1 for 2156-2171, and **old f-3 from field 3,666 to the end** (stable, the final page equal). V1 reproduces the golden to field 3,532, so it is the claim pattern. **Traced in the follow-up of 2026-11-10** (`gate3_evidence/q2a_lag_trace.txt`): *the first lost field* is a disk wait (`$03E228`, DSKBLK) that ends 2,036 cck later in the new run, because the drive model froze the disk position at an earlier motor-off (2,070 cck earlier, field 1765), followed by about 1,150 lines of work that the new run does 712 cck faster; the new run reaches the vertical-blank-counting loop at `$03E37C` 201 cck after the vertical blank of field 2030 where the old run reached it 1,123 cck before, and the loop ends one field later. *The step to three fields* (field 3,663) is a 25 Hz frame task (SOFTINT set at `$0500BA`, ended at `$0500FC`) with a two-field budget of 624 lines: its heavy frames overrun by 7-12 lines in both runs (old 2 overruns in 3300-3800, new 3), each overrun drops a two-field slot. **Open:** the per-grant attribution of the 2,070 cck, the 712 cck and the 3 lines per heavy frame; and the freeze of the disk position at motor-off is a modelling convention of `am_drive.c`, not hardware behaviour. (d) From field 3,533 the headers matter again (the sprite pointers walk through memory, +4 per field; the new rule reads a header one field earlier than the old).
- **Candidate causes tested:** (1) the 68000's grants and (2) the blitter's odd-slot rule: **both act** (variants V3/V4; the first differing accesses above); (3) in-memory header words / pointers changed after line 1: **State of the Art's strip and its later sprite appearances**, **not** the mouse-pointer sprite (no title's first divergence is its header); (4) VSTART in 2-24: not the first cause in any title (the demo's headers are VSTART 44 and null); (5) the armed flag: T13 shows it in the unit test; in Workbench 1.3 V1 (which keeps the new armed behaviour) reproduces the golden, so it plays no part there; in State of the Art's strip it was **not isolated** (the header words differ, which is enough to explain the picture).
- **The music against the picture** (follow-up, `q2a_lag_trace.txt` 3): the music player's CIA-B timer ticks are identical to within 40 cck up to field 2331, then **constantly 16.8 ms later** in the new run; with the picture 20 ms late from 2156 and 60 ms from 3,666, the music is ahead of the picture by 20 ms (2156-2330), 3.1 ms (2331-3664; the old run's own relation) and **43 ms (from 3,666)**.
- **Are the new frames the right ones?** *Every moved frame that was looked at is a coherent picture of the same program; none is damaged.* The one visibly different content, field 238's strip, is **an old artefact removed** (the program wrote null pointers; the old rule read stale ones). The rest are the same pictures at a different phase. **What I cannot show:** *nothing in the sources says which phase is the original machine's.* The sources (node0169, node00BE) support the rule (the pointer-update interval ends at line 25), not the three-field lag of *State of the Art*. **This is the point for Francesco**; I did not stop, because every cause is explained and no frame is wrong by the program's own intent, and I kept the golden re-record as **a commit of its own** (`bcfeadc7`) so that it can be reverted alone.

**The S2 presumption** (a trace of the sprite gate at line 25, all four titles; section 4 of `q2a_rundown.txt`): holds for the steady state. The gate is off at line 25 and on later in the field only at **boot (field 105, all four titles)** and at the **first enabling** (Workbench 1.3 field 519, line 31; State of the Art field 237, line 92); after it it stays on (those two titles) or never comes on in the run (Capricorn One; Spooky Town for 7,544 off fields). No title toggles it from field to field.

## 6. The goldens (README step 6, regenerate and compare)

`golden/workbench_13/manifest.txt` (17 F lines, `END` `e1ce9bfd…` → `ab299a34…`) and `golden/state_of_the_art/manifest.txt` (11,032 F lines, six of the nine `S` anchors, `END` `a24f1cbf…` → `a0440995…`) regenerated with `refexport --commit be2fe931` (the code's commit) and each title's original `--title` and `--stages`; **the `machine` line, `F`, `S` (State of the Art), `END`: nothing else differs**. `golden/capricorn_one` is untouched. **State of the Art's `S` anchors are field numbers declared on the old timeline**; with the demo up to three fields late, seven anchors carried a neighbouring scene's frame. **Follow-up commit `9367127b`** re-anchors them in place, marked R0557 with "Was: ...", by R0549's recipe (the old frame hash found again in the new F lines at the same position in its run of equal fields): `dragon_faded_black` 2172 -> 2173, `first_dancer_scene` 2338 -> 2339, `pastel_scenes` 3449 -> 3450, `part_04C000` 7598 -> 7601, `part_04F000` 9464 -> 9467, `final_part_040000` 10854 -> 10857, `end_page` 12564 -> 12567 (`loader_text_screens` and `spaceballs_dragon` unchanged); the manifest's `S` lines and the profile were regenerated, and **the new `S` hashes equal the old ones**. Consumers of the file: the exporters (`S` and profile `P` lines), `oracle progress` (reads the manifests' `S` lines relatively, so it follows), and the Oracle scripts that pass `--stages`; no test pins an `S` hash, and the board images' "stages=off" is another option. **The two commits `bcfeadc7` and `9367127b` revert together.** `profile_host.txt` of the two titles **regenerated alone on an idle host** (load 0.9; host time, not compared): Workbench 1.3 19.9 % (was 19.5), State of the Art 24.0 % (was 23.9), the `machine` line `be2fe931`.

## 7. The Oracle (`tests/host/oracle_r0557.sh`; `gate3_evidence/oracle_r0557.txt`)

`refexport id=bcfeadc7…` (the code's tree): **R0557 STEP 6 AND ORACLE: PASS**: (G) the patched Reference's F lines equal the re-recorded goldens on the three titles, (O) the machine (serial) against the patched Reference at epsilon = 0 on the three titles and on *Spooky Town*: frames exact on every field (12,800 / 12,000 / 6,000 / 18,500), audio 0 samples differing. Cores schedule: see section 7.1.

**Spooky Town on the host** (`gate3_evidence/spooky_host_frames.txt`): 3,544 of 17,001 frame hashes differ from the pre-R0557 machine; the credits' scene (t about 300-350 s): **2001 of 2001 fields differ**, the columns scene (t about 140-151 s): 514 of 551. Looked at (fields 7000, 7100, 7300, 15500, 15750): the credits' background is a complete diamond pattern with no black rectangle (old: irregular black areas), the columns' wall is complete (old: black strips and holes). **One dark vertical band behind the skull/crystal remains in the same place in every frame looked at; it is [unknown] whether it is the demo's own design.** Crops are in `/home/francesco/aminds-build/r0557-research/`, outside the repository.

### 7.1 The cores Oracles
**The brief named R0541's `oracle_cores.sh` and R0553's `oracle_spooky_r0553.sh`; on this tree they are stale** (R0555 superseded them: its notes say "R0541's `oracle_cores.sh` is superseded for R0555's runs by `oracle_r0555.sh`"). I ran `oracle_cores.sh` first (`gate3_evidence/oracle_cores_r0541_stale_partial.txt`, stopped by me during *Capricorn One*): on *State of the Art* its checks (1) serial and cores outputs SAME, (2) F lines equal the re-recorded golden, (3) barriers identical serial against cores, (4) frames and audio against the Reference at epsilon = 0 **pass**; its check (5) and rule (6) **fail for reasons that are R0555's** (`fqw` 3,108 and `ww` 0 where the script expects `fqw` 0 and `ww` = the F lines; the cores run's barrier stream is one longer than the serial one, D10.1's "at least as long"). I then ran **`oracle_r0555.sh`** (the current schedule's Oracle, all four titles, `gate3_evidence/oracle_r0555_cores.txt`): **"ORACLE R0555: epsilon = 0 (state_of_the_art capricorn_one workbench_13 spooky), every check holds, and an rcm FINDING - reported"** (82 `[PASS]`, no `[FAIL]`; rcm is a host measure, above 100 us on this host, exit 5 by that script's own rule). `oracle_spooky_r0553.sh` was not run (the same staleness; `oracle_r0555.sh` carries *Spooky Town*).

## 8. Mutants (`tests/host/mutate_sprite_ctrl_line.sh`; `gate3_evidence/mutants_final.txt`)

Same edit in both trees by pattern (exit 3 if absent), the test built against each tree's sources with the libraries' flags; **M0 passes in both trees; M1-M8 are killed in both trees, by at least the cases named; E1-E3 pass in both trees, as predicted**.

| mutant | named | measured (identical in both trees) |
|---|---|---|
| M1 the constant 24 | T1, T5c | T1 T2 T3 T5a-c T6a-c T8 T9 T12 T13 |
| M2 the constant 26 (= `vpos <= 25`) | T2, T6c | T2 T6a-c T8 T9 |
| M3 `vpos == 24u` (the return fires on line 24 only) | T1, T5c | T1-T4 T5a-c T6a-c T8 T9 T11 T12 T13 |
| M4 the standard test inverted | T1, T11 | T1-T4 T6a-c T8 T9 T11 T12 T13 |
| M5 the standard test removed (NTSC takes PAL's line) | T11 | T11 |
| M6 the return before the 0 -> 1 reset block | T1, T8 | T1-T4 T8 T9 T10 T11 |
| M7 the return after `dma_slot_taken = 1u` | T5c | T5a T5b T5c |
| M8 the 0 -> 1 reset behind the DMACON gate | T10 | T10 |
| **E1** the return before the slot-owner test | — | equivalent: a non-sprite hpos returns at the slot-owner test with no side effect, so the order of the two returns is not observable |
| **E2** the return before the DMACON gate (after the reset) | — | equivalent: the gate returns with no side effect, and on lines >= 25 the new return never fires (the spec's own reason) |
| **E3** `can_fetch`'s line-0 term removed | — | equivalent **under S3 (b)**: the early return precedes `can_fetch`, so line 0 never reaches it (the spec's mutant belonged to S3 (a)); the term is dead code, kept |

**Note on M3.** The spec's "`vpos != 24u` (fires on line 24 only)" is ambiguous as a condition; I implemented the described behaviour (`vpos == 24u`): the return fires on line 24 only.

## 8b. The Spooky Town dark band (follow-up; `gate3_evidence/q2a_spooky_band.txt`; described, not decided)
The band is in the old machine too (the same x range, 538-617 on line 80, inside larger black strips). It is the **playfield** showing through (with sprite DMA off the frame is the skull on a dark navy field; the whole wall is sprites). All eight sprite channels are active on every line of the new machine and fetch all sixteen slots (line 150: DATA/DATB of sprites 0-7 at hpos `$15`-`$33`); the Copper writes each sprite's POS twice per line, so the eight sprites show twice (16 copies of 16 pixels) in **two contiguous blocks, lores x 160-270 and 306-416**, and the 36 lores px (72 hires) between them are covered by no sprite: that is the band. Whether it is the demo's design (the skull's place) or a lack of channels (all eight are in use) the sources do not say.

## 9. `verify` on a clean clone

`git clone --no-hardlinks` of **`3ee4ffae`** (the last code/CMake commit; later commits change documents only), `cmake -B build-verify -S . -DCMAKE_BUILD_TYPE=Release && cmake --build build-verify -j3 --target verify`, TMPDIR outside the clone, nothing else running: **`VERIFY_EXIT=0`**, 16:47-17:47 (60 min), **33,354 `[PASS]`, 48,565 lines, no top-level `[FAIL]`** (`gate3_evidence/verify_summary.txt`). R0557's lines: `test_sprite_ctrl_line` 61 checks, 0 failures in each tree; `check_reference_frozen` "plus 6 correction(s)"; T-REFGUARD of R0557 and the four earlier guards PASS counting six; CS7, B12 and RB4/RB5 with R0557's pins. **Two earlier runs stopped within minutes, at a defect of mine in `CMakeLists.txt`**: the echo line I added for the new test had an apostrophe ("field's"), then parentheses ("(PAL)"), in a string the generated Makefile passes unquoted to `sh` (commits (7) and (8)); both runs reached the line before any R0557 command ran. I then screened every command of the `verify` target with `sh -n`.

## 10. Deviations, each recorded

1. **18 failing checks on the unchanged trees, not 17** (the commit message of (1) says 17; T8 has two checks).
2. **Three frozen checks in R0496's test** pinned line 1 and were not on the ADR's list (section 4).
3. **A whole NTSC machine does not compose in the machine tree** (`am_machine.c:142`, R0518, "PAL only", returns `AM_ERROR_INVALID_ARGUMENT` after the timing, chipset, bus and memory are composed): the NTSC case runs at bus level, ignoring that status for the NTSC profile only, as `test_agnus_skeleton.c` does; **NTSC is not a shipped machine**, T11 is the rule's only NTSC coverage (the Reference composes it whole). A finding, not a change.
4. **T6a's expectation is sixteen denials, not eight** (the spec's "eight odd slots"): all sixteen sprite slots are odd colour clocks (`$15`..`$33`). A test-authoring slip in the spec, corrected in the test.
5. **Two measured facts of the harness**, recorded: `dma_slot_taken` read after a step shows the claim of the position the beam is now at; interlace in the clock needs BPLCON0's LACE bit (`am_timing_set_interlace` alone is overwritten by the chipset).
6. **`pkill -f` (a rule violation).** When I rebuilt the exporters after the first serial Oracle run had started, I stopped that run with `pkill -x refexport`, `pkill -x refexport_new` and **`pkill -f "bash releases/R0557_Spooky_Artefacts/tests/host/oracle_r0557.sh"`**, in one command. *What it was meant to stop:* my own Oracle script and its two exporters. *What else may have matched:* `pkill -x` matches every process of that exact name on the host, so a `refexport` or `refexport_new` of any other session or of the concurrent `ctest -j3` of mine (`r0542_bf_e2e` runs `refexport_new`) may have been killed; `pkill -f` matches the whole command line of any process, so any process whose command line contained that script path may have been matched. I saw no effect outside my own runs, but I cannot exclude one. The shell that ran the command also exited (code 144). I did not use `pkill` again; later stops used `kill <pid>` with pids read from `ps`/`pgrep -x`. The four ctest failures were re-examined (section 4) and `verify` ran on a clean clone afterwards.
7. (withdrawn: `profile_host.txt` was regenerated, section 6.)
8. **The Gate 2 N3 row** ("both emulators suppress sprite DMA on the field's last line; the machine does not; A1 does not propose it"; trigger: a sprite channel reaching VSTOP = the last line, or hardware evidence) is **carried here for the freeze's register edit**; no register file is touched by Gate 3.

## 11. Files

- New: `tests/host/test_sprite_ctrl_line.c`, `mutate_sprite_ctrl_line.sh`, `check_reference_correction_r0557.sh`, `oracle_r0557.sh`, `declared/src__machine__am_chipset.c.patch`, `q2a/` (the run scripts, `ppmtool.py`, `instrument/*.diff`); `reference/corrections/R0557_sprite_control_line.patch`; `docs/gate3_evidence/*` (text only: no ROM, ADF or firmware byte, no ADF-derived pixel; the picture crops are outside the repository).
- Amended where they live: `tests/machine/test_sprite_dma.c`, `tests/machine/test_blitter.c`, `releases/R0496_Blitter_Nasty_Unit/tests/host/test_blitter_nasty_unit.c`, four guards, CS7's script, `tests/check_smp_barrier.sh`, R0540's identity output.
- **Not done here, by the authority boundary:** no tag, no merge, no board image, nothing in `/home/francesco/aminds-target-images/`, no run sheet, no register edit. Bare-Metal Target Validation is Francesco's.

## Verify on a clean clone of the head after the stages re-anchoring (coordinator, 2026-11-10)

The clone is of `284d2b0f`, made with `git clone --no-hardlinks` and detached. Its status was clean. TMPDIR was outside the clone.

| | |
|---|---|
| Result | **VERIFY_EXIT=0** |
| `[PASS]` lines | 33,354 |
| Lines beginning `[FAIL]` | 0 |
| Log sha256 (not committed) | begins `a10a6d08ff1cbfbd` |

This covers `bcfeadc7` and `9367127b`, the goldens and the stages, together.

The golden question for *State of the Art* (the lag traced in `q2a_lag_trace.txt`) is put to Francesco as "R0557 SOTA: a/b". Until he answers, `bcfeadc7` and `9367127b` stand as proposed.

## His decision on the State of the Art golden (2026-11-14)

The question was put to him as "R0557 SOTA: a/b".
- (a) Accept the new golden: the lag is traced in `q2a_lag_trace.txt`. At R0557's sitting he listens to whether music and picture stay together, and if they do not, the question returns to him. The drive's motor-off position freeze is registered as an open row.
- (b) Do not accept it, and study the drive convention first.

His reply, verbatim: *"R0555: Q1 a, Q2 a; R0557 SOTA a"*.

So `bcfeadc7` (the goldens) and `9367127b` (the stages) stand.

R0555 FROZE the same day, and `main` was merged into `r0557-gate3` (`35432bd5`). The merge changes no build input against the verified `284d2b0f`: `git diff --name-only` lists documents and captures only.
