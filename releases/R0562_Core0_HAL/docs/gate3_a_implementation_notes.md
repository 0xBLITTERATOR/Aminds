# R0562 proposal A - Gate 3 implementation notes (the record digests computed only while a line is attached; ADR-0066 Amendment A2 [the draft's letter])

**Model in force: Claude Sonnet 5.5** (`claude-sonnet-5-5`), Gate 3 on Sonnet as the draft's escalation line says (proven pattern). No fallback observed. **Bounds:** `docs/adr_0066_a2_digest_draft.md` revision 3, **RATIFIED** by Francesco 2026-11-16: *"R0562 A: ratifico"* (as received); `docs/domande_ratifica.md` Q3 a sets the proofs. **Branch** `r0562-a-gate3`, worktree `/home/francesco/aminds-build/r0562a-wt`; build trees and scratch under `/home/francesco/aminds-build/r0562a-*`, TMPDIR `/home/francesco/aminds-build/r0562a-tmp`. **The unchanged machine** for every comparison is `ee466a89` (the branch's head at Gate 3's start; `git archive` in `r0562a-base-src`, built in `r0562a-base`, Release). Nothing is tagged, merged or frozen; nothing was run on the board; nothing was written to `/home/francesco/aminds-target-images/`; `reference/` is untouched.

**Commits on `r0562-a-gate3`** (pushed): `d426d7d4` (1) the tests first; `070cd56c` (2) the golden barrier chains recorded by the UNCHANGED machine and the tests-first readings; `2e644026` (3) the code, the amendments where they live, the declared hunks, the proofs' scripts; then the board-build script, the mutants' runner repairs, the evidence and these notes (the list is `git log ee466a89..HEAD`). The verified tree is the clean clone of `2e644026`; every later commit changes tests' scripts, evidence and notes only (`git diff 2e644026..HEAD -- src include tools reference golden` is empty, checked at the last commit).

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

@@PROOFS@@

## 6. Deviations, and what is not established

@@DEVIATIONS@@
