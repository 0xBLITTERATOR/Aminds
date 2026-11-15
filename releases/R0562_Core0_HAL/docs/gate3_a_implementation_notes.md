# R0562 proposal A - Gate 3 implementation notes (the record digests computed only while a line is attached; ADR-0066 Amendment A2 [the draft's letter])

**Model in force: Claude Sonnet 5.5** (`claude-sonnet-5-5`), Gate 3 on Sonnet as the draft's escalation line says (proven pattern). No fallback observed. **Bounds:** `docs/adr_0066_a2_digest_draft.md` revision 3, **RATIFIED** by Francesco 2026-11-15: *"R0562 A: ratifico"* (as received); `docs/domande_ratifica.md` Q3 a sets the proofs. **Branch** `r0562-a-gate3`, worktree `/home/francesco/aminds-build/r0562a-wt`; build trees and scratch under `/home/francesco/aminds-build/r0562a-*`, TMPDIR `/home/francesco/aminds-build/r0562a-tmp`. **The unchanged machine** for every comparison is `ee466a89` (the branch's head at Gate 3's start; `git archive` in `r0562a-base-src`, built in `r0562a-base`, Release). Nothing is tagged, merged or frozen; nothing was run on the board; nothing was written to `/home/francesco/aminds-target-images/`; `reference/` is untouched.

**Commits on `r0562-a-gate3`** (pushed): `d426d7d4` (1) the tests first; `070cd56c` (2) the golden barrier chains recorded by the UNCHANGED machine and the tests-first readings; `2e644026` (3) the code, the amendments where they live, the declared hunks, the proofs' scripts; then the board-build script, the mutants' runner repairs, the evidence and these notes (the list is `git log ee466a89..HEAD`). The verified tree is the clean clone of `2e644026`; every later commit changes tests' scripts, evidence and notes only, plus the date correction of the coordinator (2026-11-16 to 2026-11-15) inside comments of `src/` and `include/` (`git diff 2e644026..HEAD -- src include` shows 5 changed lines, all that date; `tools reference golden` unchanged).

## 1. What was built

`src/machine/am_bus.c`: `bus_rec_close(am_bus_t *bus, am_den_record_t *rec)` is now exactly `if (bus->den_retain) { am_den_record_close(rec); am_pa_record_close(rec); } else { am_den_record_seal(rec); }`; its two callers (`bus_den_close`, `am_bus_den_machine_reset_begin`) pass the bus. `src/machine/am_denise.c`: `am_den_record_seal(rec)`, whole body `rec->closed = 1u;`, placed after `am_den_record_close`; `include/aminds/am_denise.h`: its declaration. Nothing else in `src/` or `include/` changed except comments: `am_bus.c` (the hand-over comment, `digests final`), `am_cores.c:32` (`digests included`), `am_bus.h` (`nothing is hashed`), reworded as the draft's item 7 requires. `am_den_record_close`, `am_pa_record_close`, the record's layout (`sizeof(am_den_record_t)` = 6,680, `offsetof(digest)` = 32: the `_Static_assert` at `am_denise.h:245` holds unchanged), the Reference and the HAL are not touched.

## 2. The tests, first (D: "Proofs owed")

Written against the unchanged machine, in R0562's own `releases/R0562_Core0_HAL/tests/host/` (CMake: root `CMakeLists.txt`, block "R0562 proposal A", ctest `r0562a_*`, the same commands in `verify`):

| test | what it is |
|---|---|
| `test_digest_skip.c skip` (T-SKIP) | synthetic run B: with **no line** every closed pool record holds both digests absent (0) while its recompute is non-zero; with a line from the start every closed record from the attach on holds digests equal to their recompute; **attach at serial 626, detach at 1,562**: digested inside, absent outside; a **machine reset** with a line pushes a reset-only record with both digests non-zero, with no line leaves it absent and the FIFO empty |
| `test_digest_skip.c chain` (T-CHAIN) | run B, 12 fields, a line attached: the barrier count (3,744), the chain over every barrier hash and R0542's F-line digest equal the golden recorded by the **unchanged** machine (`r0562_barrier_chain.golden`) |
| `test_digest_skip.c diff N F` (T-DIFF; N = -1 the synthetic run B, 0-2 the titles; F fields) | the differential: no line against a line attached on the **R0541 harness** (`cores_harness.h`) for run B, *State of the Art*, *Capricorn One*, *Workbench 1.3*: same steps and F lines, R0542's F-line digest (a FNV over each F line's `frame_hash`, `audio_hash`, `rows_hash`, `samples`, `lines`), the row chain, the line and sample counts, then `memcmp` of the 68000 (96 bytes), the timing (32) and the chipset (560, but `den_rec` and `clx_merged`, see deviations), a byte FNV of memory and drive; the line arm's barrier chain and F-line digest against the golden |
| `test_cores_digest_skip.c` (T-CORES-NOLINE) | the cores schedule with no line on `aminds_machine_cores_check` (`AM_CORES AM_CORES_CHECK`), run B, delays 0 and seeds 1-4: output equal to the serial reference's, every closed pool record digest-absent |
| `check_r0562_digest_structure.sh` (+ `--selftest`, 7/7 mutants killed) | D1-D7: the seal declared once and defined once with the body `rec->closed = 1u;` beside `am_den_record_close`; `bus_rec_close` exactly `if (bus->den_retain) { am_den_record_close(rec); am_pa_record_close(rec); } else { am_den_record_seal(rec); }`; its two callers pass the bus; the three digest functions called only from it; `closed` written only by `am_den_record_open`, `_close`, `_seal`, all in `am_denise.c`; the three comments reworded |
| `check_component_observation.sh` R12 and R15 (f) | R12's writer list gains `am_den_record_seal`; R15 (f) pins the **reader set** of Denise's `digest` and the copy's `paula_digest` by function and count (written in `am_den_record_close`, zeroed in `_open`, copied in `bus_den_closed_push`, read in `line_barrier` and `am_machine_line_barriers`, nowhere else) |
| `spooky_old_new.sh` | *Spooky Town*, the old build against the new build, both with no line, on R0558's `r0558_prof.c` with `-d` (used in place, compiled against each build's `libaminds_machine.a`) |
| `oracle_r0562a.sh`, `build_r0562a_images.sh` | the Oracle and the board build check (section 5) |

**Tests-first readings** (`docs/gate3_a_evidence/tests_first.txt`, commit `d426d7d4`'s tree, whose `src/` and `include/` equal `ee466a89`'s): T-SKIP **23 checks, 3 failures** (S1 digests absent with no line, S3 the window, S4b the reset with no line); T-CORES-NOLINE **7 checks, 1 failure** (digest-absent pool); the structure check **10 rules fail**; `check_component_observation.sh` **R12 (b) fails** (the writer list names a function that does not exist) and (7c) with it; T-CHAIN, T-DIFF (run B, *Workbench 1.3* 400 fields) **pass**, as they must on the unchanged machine (they are the equality, not the skip). The goldens were recorded by the unchanged machine (`--record`): run B, then each title at 400 and 1,500 fields.

## 3. Amended where they live, and the pins

| what | where | change |
|---|---|---|
| R12's writer list, R15 (f) | `tests/check_component_observation.sh` | as above, each with a dated bracketed amendment line; **one more edit, a repair flagged in section 6:** R15 skips `src/hal/rpi4/core0_probe.c` as empty by design |
| `R0541_CCO_PIN` | `tests/check_smp_barrier.sh:1016` | moves once, to `bce16514d6d6c43c...` (was R0558's `a04a07e542062d9a...`), a dated amendment line beside the history |
| ADR-0080's mutant 14 | `releases/R0541_Denise_Core1/tests/host/mutate_cores.sh` | both patch strings read `bus_rec_close(bus, rec);` for `bus_rec_close(rec);`, dated note; the mutant is unchanged. On the changed code it is killed on a no-line cores run (mutant 3 below) |
| CS7 (R0541's OFF preprocessed identity) | `releases/R0541_Denise_Core1/tests/host/off_preprocessed_identity.sh`, `releases/R0562_Core0_HAL/tests/host/declared/{src__machine__am_bus.c,src__machine__am_denise.c,include__aminds__am_denise.h}.patch` | **found by running it** (the draft's list did not name it): the OFF preprocessing of `am_bus.c`, `am_denise.c`, `am_denise.h` and every unit that includes them moved. The three declared hunks, cut against `09558f1d` plus every earlier declared hunk (the OFF-visible parts: the AM_CORES comment rewordings are not in the base), are applied strictly last; every other byte is still held. CS7 passes |
| CS10 | `tests/check_cores_structure.sh` | **found by running it**: the check library gained a consumer (`test_cores_digest_skip`, named `test_cores_*` because CS10's wrapped-executable rule requires it) - the list is amended, dated |
| the three comments | `am_bus.c` (hand-over), `am_cores.c:32`, `am_bus.h` (`den_retain`) | reworded (outside every comment-blind check); `check_r0562_digest_structure.sh` D7 pins that the old phrases are gone |

Checked and **not** moved, as the draft's list says: R15 (a) (`am_pa_record_close` still called once, from `bus_rec_close`), R15 (e); R0526's J06 and R0527's P26 (their anchors are the text of the two close functions, unchanged); CS2, `check_hash_coverage.sh`, `check_smp_barrier.sh` apart from the pin; the direct callers of `am_den_record_close` in `tests/`; the `sizeof`/`offsetof` asserts.

## 4. Mutants

`tests/host/mutate_r0562a.sh` (scratch tree of the working tree, Release; each mutant read by T-SKIP, T-CHAIN, T-DIFF run B, T-CORES-NOLINE, R12/R15 `check_component_observation.sh`, `check_r0562_digest_structure.sh`); evidence `docs/gate3_a_evidence/mutants_run1.txt` (control and mutants 2, 4-11) and `mutants_run3_m1_m3.txt` (1 and 3, after two repairs of the runner, section 6).

| | mutant | killed by |
|---|---|---|
| 0 | control: a comment | passes every instrument |
| 1 | the skip applied while `den_retain` = 1 (the condition made false) | T-SKIP, T-CHAIN, structure |
| 2 | **`closed` not set on the skip path** (the seal does nothing) | T-SKIP, T-CHAIN, T-DIFF, **T-CORES-NOLINE**, structure |
| 3 | **ADR-0080 mutant 14 on the changed code**, the restated patch, on a no-line cores run | **T-CORES-NOLINE alone** (the serial test does not build with it: `den_cores` is an AM_CORES member): `AM_CORES_CHECK FAILED: D4.3: a record published before its hand-over (pub already reached it, or it is not closed)` |
| 4 | **a digest read added in the no-line path** | **R15 (f)** and the structure check |
| 5 | the condition inverted | T-SKIP, T-CHAIN, T-CORES-NOLINE, structure |
| 6 | Paula's digest dropped from the attached path | T-SKIP, T-CHAIN, R15 (a), structure |
| 7 | Denise's digest dropped from the attached path | T-SKIP, T-CHAIN, T-DIFF, structure |
| 8 | the machine reset's close skips the digests whatever the line | T-SKIP (S4), structure |
| 9 | a second writer of `closed` in `am_bus.c` | structure (D6) alone |
| 10 | the digest zeroed explicitly on the skip path | R15 (f) and structure alone |
| 11 | the seal perturbs a record field (`first_hpos`) | T-DIFF (no line against line), structure |

**11 of 11 killed.** **Behaviourally equivalent (killed by structure alone or by structure and the reader-set rule only): 4, 9, 10** - nothing the machine computes changes under them, which is why the structure rules exist. Mutant 1's first form (`if (0)`) failed to compile (`-Werror=unused-parameter`) and so was "killed" by the build, which proves nothing: it was replaced by `if (bus->den_retain & 0u)`. Mutant 8 is not seen by T-CHAIN because run B holds no reset; the titles' Oracle runs hold none either (the exporter's `/KBRST` path is not exercised by these four), so **S4 is the only behavioural witness of the reset-closed call site**.

## 5. Proofs

All on builds of `git clone` heads outside the work tree: the candidate is `2e644026`'s tree (Release `r0562a-orabuild`, Debug `r0562a-cleanbuild` for verify); the unchanged machine is `ee466a89` (`r0562a-base`, Release).

**P1. The Oracle at epsilon = 0 (`oracle_r0562a.sh`, `docs/gate3_a_evidence/oracle_run.txt`): PASS on all four titles.** refexport/refexport_new/refexport_cores attach a line, so these runs exercise the attached path (the limit the draft states). Per title: manifest, rows, raw audio and the **barrier stream with its eight group hashes (the whole-machine hash at every line)** byte-identical (`cmp`) to the unchanged machine's, `oracle barriers` PASS identical; F, S and END lines equal `golden/<title>/manifest.txt`'s (the three titles); `oracle frames` and `oracle audio` against the Frozen Reference VERDICT PASS (all fields exact, 0 admitted); the cores schedule (`refexport_cores`, **delay seed 1 only**) F/S/END equal, barrier, rows and audio byte-equal prefixes of the serial run's, `ww` = `mw` = 0.

| title | fields | barriers identical | frames exact | audio samples differing |
|---|---|---|---|---|
| *State of the Art* | 12,800 | 3,993,600 | 12,800 | 0 of 14,164,800 |
| *Capricorn One* | 12,000 | 3,744,735 | 12,000 | 0 of 13,282,107 |
| *Workbench 1.3* | 6,000 | 1,872,000 | 6,000 | 0 of 6,639,750 |
| *Spooky Town* | 18,500 | 5,772,000 | 18,500 | 0 of 20,472,562 |

**P2. The skip path.** (a) T-DIFF, no line against a line attached, on the R0541 harness: *State of the Art*, *Capricorn One*, *Workbench 1.3*, each at 400 and at **1,500 fields**, and run B: **every comparison equal** (steps, F lines, F-line digest, row chain, line and sample counts, `memcmp` of 68000, timing and chipset, memory and drive digests); the line arms' barrier counts (124,800 and 468,000) and chains equal the goldens recorded by the unchanged machine (`candidate_tests.txt`). (b) T-SKIP 23/0, T-CHAIN 4/0, T-CORES-NOLINE 7/0 (delays 0 and seeds 1-4). (c) ***Spooky Town*, old build against new build, both with no line, 18,500 fields** (`spooky_old_new.sh`, `r0558_prof.c -d`): `steps 698964222 samples 20472562 state b47e47fc6b53fac7 stream 1e73f036186c0f3d` identical in both builds.

**P3. Golden files unchanged:** `git diff ee466a89..HEAD -- golden reference` is empty; `golden/<title>/manifest.txt` equal in P1; no golden hash moved.

**P4. The host test suite (`verify`, clean clone).** Run in two parts. Part 1 (everything up to R0536's unit script) **passed**, then `verify` stopped at R0536's `T10`/`T11` (live barrier tests over pinned pthreads: "worker dead"), **which fail identically on the unchanged tree** (`ee466a89`'s `run_unit_tests.sh` under `flock`, same host: T10 FAIL, T11 PASS; the clean clone: T10 FAIL, T11 FAIL) - a host-load flake of `src/hal/rpi4/smp_bar.c` tests, nothing in `src/machine`; `docs/gate3_a_evidence/verify_r0536_flake.txt`. Because `verify` stops at the first failing command, part 2 ran the **remaining 189 commands of the generated `verify` recipe** (`CMakeFiles/verify.dir/build.make` lines 864-1052, each run in order, failures recorded): **188 passed, 1 failed** - the R0543 mutation runner, whose unmutated copy failed CD1 because it does not copy R0562's declared directory (a pre-existing omission of the instrument commit, same on `ee466a89`); repaired (section 6, 3) and shown to pass its unmutated-copy check and the first mutants (the full 76-mutant run was not repeated). Part 2 includes R0541's `mutate_cores.sh` **26/26 killed with mutant 14 restated**, CS7, CS10, B11/B12, the R0562 commands (T-SKIP, T-CHAIN, T-DIFF x4, T-CORES-NOLINE, structure and its selftest), and every check this note names. `ctest` was not run separately.

**P5. The board build (`build_r0562a_images.sh`, `board_build.txt`, `r0562a_images.txt`), clean clones, absolute toolchain file, nothing placed in the target-images directory:** the **shipped Kickstart image builds** at the base (D0) and at the head (D1), and the **default image** (no ROM, no diskette) builds (K); `main.c`'s and `mmu.h`'s `sizeof`/`offsetof` `_Static_assert`s and `am_denise.h:245`'s are part of those compiles and hold unchanged; `tools/check_rpi4_boot_image.sh` **41 PASS on each of the three**; the shipped configuration line (`R0546 flip: ON, cut: ON, cal: OFF`) and no probe token in D0 and D1; **D1 differs from D0** (expected). Both kernel8.img are 939,764 bytes.

| image | kernel8.img sha256 |
|---|---|
| D0, shipped Kickstart, unchanged machine (`ee466a89`) | `efca276300183916d3a1f7da999acef7e951550a7918bcc8895f2f8133b2b198` |
| **D1, shipped Kickstart with A (the head)** | **`bed9e23e91296c10db75ab67865fb428d2c2dc97a864e820cc59202c5856864e`** |
| K, default image with A | `7aaf4d0dbf6532ffc8a58b3c9f6a9c18dc699d0d39b21c52a8f2f42621a562e7` |

D1 was built from the work repository's head at that time, `f61e691b` (its `src/` equals `2e644026`'s; the later date correction touches comments, so the final head's shipped image hash will differ: **rebuild at integration; the figure above is the code's, not the final commit's**).

## 6. Deviations, and what is not established

**Deviations (recorded, not hidden):**
1. **A repair that is not mine, flagged:** the instrument commit `8484f870` leaves `tests/check_component_observation.sh` R15 (8) failing on `src/hal/rpi4/core0_probe.c` (whole-file guarded, so empty in every view it reads) on `ee466a89` itself. I made R15 skip it as empty by design (bracketed, dated line); the pin moved once for both edits. Whoever integrates the instrument should confirm this is the repair they want.
2. **CS7 and CS10** were not in the draft's list of tests that break (section 3); both found by running them and amended where they live. The cores test is named `test_cores_digest_skip` because CS10 requires `test_cores_` for a wrapped executable.
3. **A second pre-existing omission repaired:** `releases/R0543_Cores_Default_Flip/tests/host/mutate_default_flip.sh` did not copy R0562's declared directory into its scratch tree (CD1 failed on the unmutated copy). One line added, bracketed.
4. **The differential's chipset comparison excludes `den_rec` and `clx_merged`.** `den_rec` is `am_chipset_state_equal`'s own exclusion; `clx_merged` is the line driver's mask, which a barrier clears while a no-line run lets accumulate and nothing reads - it differs by design between the arms. Both arms run on the same static machine so every other pointer is the same address. The memory and the drive are compared by a byte digest, not `memcmp`.
5. **The oracle's cores arm used one delay seed per title** (R0559 used two), the host being saturated. The cores no-line test used seeds 1-4 on run B.
6. **Test-authoring bugs found and fixed:** T-SKIP S2 first counted the boot's records (closed before the attach) as wrong; the mutants' runner first judged a mutant that does not compile (mutant 1's `if (0)`, `-Werror=unused-parameter`; mutant 3 on the serial build, `den_cores`) as killed by the build - now each test builds separately and a build failure is not a kill; the structure selftest's first D2 mutant named an anchor that did not exist.
7. **Declared-patch and pin edits for the date correction** (the coordinator's date correction of the session's dating error; those edits landed inside the commit before the final one, the notes' own dates in the final one): `sed` over the files that held the string, including `src/hal/rpi4/CMakeLists.txt` and R0562's declared patch of it; the patch's sha pin (`tests/r0542_frozen_view.py` `R0562_DECLARED`) and `R0541_CCO_PIN` were recomputed to follow (`b7d40006...`); B11, B12, CD1, CS7, CS10, R15 and the structure check were re-run and pass. `check_r0562_instrument.sh` P3c fails (see below).

**Not established:**
- **The saving.** Nothing here measures a cycle on the board. The 1.4-3.9 k cycles a line is the draft's estimate (4-6 cycles a byte assumed), unmeasured; the instrument reads it. The shipped image's behaviour on the board with A is not run (his Q3 a: no board row).
- **The no-line path on the board** is not exercised by any image the Oracle uses; it is shown by the reader set (R15 (f), D1-D7), T-SKIP, T-DIFF, the cores no-line run and *Spooky Town*'s old-against-new run, all on the host.
- **The *Spooky Town* differential is old against new, no line, at 18,500 fields** (r0558_prof's end-state hash covers the 68000, the beam clock, a few chipset words and the CIA timers, not the whole chipset); the attached path on *Spooky Town* is the Oracle's (P1). T-DIFF's three titles run 1,500 fields, not the titles' full lengths.
- **The reset-closed call site's skip is witnessed by T-SKIP S4 only** (mutant 8); none of the four titles' runs holds a machine reset.
- **`verify` did not run as one uninterrupted command** (P4): the R0536 live tests fail on the unchanged tree under this host's load, and the tail was run from the generated recipe; the R0543 runner's 76 mutants were not re-run after its one-line repair.
- **`check_r0562_instrument.sh` P3c fails by design** on this branch: it compares the probe-OFF text of `am_denise.c` with the merge-base's, and A adds `am_den_record_seal` there. When A and the instrument are stacked its base must be A's commit. Not edited here (the instrument is another worktree's).
- The head commit's own shipped-image hash (see P5).

## Rebased onto the ratified instrument (revision 2), 2026-11-15 (coordinating session)

Gate 3 of A was built on `ee466a89`, which carries the instrument's **revision 1** (`8484f870`: digest hooks in `src/machine/am_denise.c` and `am_paula.c`, a whole-file guard on `core0_probe.c`). The instrument that was ratified (ADR-0085 A4, *"R0562 A4: ratifico"*) is **revision 2** (`r0562-gate0`, `2975f6b8`): HAL only, no `src/machine` hook, `core0_probe.c` without a whole-file guard. A's commits `d426d7d4..f96acdc0` were therefore cherry-picked onto `2975f6b8` (branch `r0562-a-on-rev2`); `r0562-a-gate3` stays as the record of the Gate as run.

- **Conflicts (one commit, `130e09e5`, nine files):** all in the instrument's own files or in the instrument's amendments of shared checks (`mutate_default_flip.sh`, `check_cores_default.sh`, `r0542_frozen_view.py`, `check_smp_barrier.sh`'s HAL list, `core0_probe.h`, the CMakeLists and its declared patch, the specification, the reader). Each was resolved to revision 2's text: A's side of each was either a date correction already applied there, the R0543 runner's line that revision 2 already carries (A4.4 item 4), or revision 1's `am_paula.c` hook entry, which does not exist in revision 2.
- **R15's skip of `core0_probe.c` removed:** it repaired revision 1's whole-file guard; revision 2 has no such guard (its header says why), so R15 (8) reads the unit and the skip would be dead text with a false comment. `R0541_CCO_PIN` recomputed for the file without it (`664100ea...`); the pin's amendment comment no longer names the repair.
- **Not changed by the rebase:** `src/`, `include/` and A's tests are A's as reviewed; `R0562_DECLARED` (the board CMakeLists patch only) is revision 2's and still matches.
- **Expected to fail on this branch alone, by design:** `check_r0562_instrument.sh` P3c (`am_denise.c` gains `am_den_record_seal`, outside the probe's macro) and P3d (`src/machine` and `include` differ from the base), because both compare to `git merge-base HEAD main`. When the instrument and A land in order, A's tree is that base.
