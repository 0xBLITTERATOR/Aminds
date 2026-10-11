# R0541 Gate 4: independent host validation of Gate 3's evidence

Date 2026-10-11. Model in force: Sonnet (Sonnet 5.5, `claude-sonnet-5-5`), as Gate 0's escalation decision and Francesco's Q6 put Gates 4-5 on Sonnet. Branch `r0541-gate3` at `dd5eb2a1` (ten commits over `d24ccda7`). Nothing was committed, pushed or run on the board. Work was done in fresh clones under `/home/francesco/projects/r0541-g4/` (outside every repository, on disk); the Gate 3 worktree and the main checkout were not touched. The ROM and the diskettes were read in place; only hashes appear here. The host: 4 vCPUs, aarch64 VM, otherwise idle, GNU 14.2.0, Release.

## Summary table

| # | Item | Result |
|---|---|---|
| 1 | `verify`, option OFF, fresh clone at `dd5eb2a1` | **31,816 PASS, 0 FAIL, exit 0** (Gate 3: 31,816/0). ON suite: **233/233** (Gate 3: 233/233); negative control crashed both tests |
| 2 | Default-image identity, `d24ccda7` against `dd5eb2a1` | plain, ks, hash, probe: kernel8.img and ELF **all 8 `cmp`-identical** |
| 3 | Oracle, three titles | **epsilon = 0 on all three**; 12 of 12 SAME; exit 5 only because of the `rcm` finding (item 7) |
| 4 | `verify` at each of commits 2-8 | 2, 3, 4 **red as run**; 5, 6, 7 green; 8 **red in one run, green in the next**; see the table |
| 5 | Frozen-assertion amendments | 10 of 11 ACCEPTABLE; 1 (B12) NEEDS FRANCESCO, low stakes |
| 6 | The four older mutation runners | `mutate_paula_code` 11/11, `mutate_window_code` 18 of 20 (+2 declared equivalent): clean. `mutate_flip` and `mutate_smp_bar` **need repairs** (below) |
| 7 | `rcm` | A finding by D10.6, a host-noise artefact by measurement; not an acceptance blocker; one question for Francesco |
| 8 | Remaining checks | all pass |
| new | T-LIVE-2's bound of 330 is not safe | one failure in this session's runs, a floor effect; **must be fixed before the freeze** |

## 1. Fresh-clone verification

- `cmake -S <clone> -B b-off -DCMAKE_BUILD_TYPE=Release; cmake --build b-off -j3; cmake --build b-off --target verify` (the invocation `run_suite_cores_on.sh` and the Gate 3 section use). Result: **exit 0; 31,816 lines matching `^ *\[PASS\]`; 0 lines matching `^ *\[FAIL\]`.** (Counting the substring `[PASS]` anywhere gives 31,817, and the three `[FAIL]` substrings are narration inside lines: two mutant-7 kill reports and one `[info]` line.) The count is equal to Gate 3's, to the line.
- `run_suite_cores_on.sh` (fresh `-DAMINDS_MACHINE_CORES=ON` tree): the stack arithmetic printed first (3 x 5,060,736 = 15,182,208 B against 65,536 KiB); "the frozen tests are compiled with AM_CORES"; **negative control: `test_machine_timed_bus` and `test_timing_master_clock` both crashed under 8 MiB (signal 11)**; `ctest` under `ulimit -s 65536`: **100% tests passed, 0 failed out of 233** (flip_identity Disabled, not run, as in the default tree); Total test time 724.32 s. "THE FROZEN SUITE PASSES AGAINST THE ON MACHINE".

## 2. Default-image identity, independently

My own script (not Gate 3's), `git archive` of `src include third_party tools firmware reference` from each of `d24ccda7` and `dd5eb2a1` into directories outside any repository, `AMINDS_IMAGE_NAME=g4ident` for both, absolute `CMAKE_TOOLCHAIN_FILE`, arm-gnu-toolchain 15.2.rel1. Plain, ks (`-DAMINDS_KICKSTART_ROM`), hash (`-DAMINDS_SMP=OFF -DAMINDS_BOARD_HASH=ON` + ROM), probe (`-DAMINDS_SMP=OFF -DAMINDS_SUBSTRATE_PROBE=ON`). `cmp` on both artefacts of each:

| config | kernel8.img (sha256, first 16; bytes) | ELF (sha256, first 16; bytes) | cmp |
|---|---|---|---|
| plain | `860764f1d394d3c0`; 631,340 | `4a5ab4c425db7341`; 770,000 | identical |
| ks | `0be524041be7d896`; 913,132 | `ef5c3a0d6be74750`; 1,054,120 | identical |
| hash | `b2395a3b01e83003`; 911,960 | `c7b84b37c1d2ae03`; 1,053,472 | identical |
| probe | `5bfaaa1c946980fe`; 615,356 | `b5f7e766f0743936`; 753,024 | identical |

The sizes and hashes differ from Gate 3's table by 8 bytes per image (631,340 against 631,348, and so on) because my image name `g4ident` is shorter than Gate 3's `r0541-identity`, and the name is embedded in the image. That is the only difference and it is the same in both trees. No build identity string differed between the two trees (both extracts read `unknown-dirty`).

## 3. Oracle, independently

`oracle_cores.sh` (build from the fresh clone, exporters `refexport`, `refexport_new`, `refexport_cores`, `oracle`), ROM and diskettes in place, host idle apart from the script (load average 1.9 at start, decaying). Exit **5**: every check holds and an `rcm` finding was read (item 7).

| title | fields | manifest / rows / audio / barriers, serial vs cores | F lines vs golden | barriers serial vs cores | frames and audio vs the Frozen Reference | seeds 1 and 2 |
|---|---|---|---|---|---|---|
| State of the Art | 12,800 | 4 of 4 SAME | 12,800 equal line by line (**3,916** with `frame_lines` not 312 or 313) | 3,993,600 identical | 12,800 exact, 0 rows differing; 14,164,800 samples, 0 differing; VERDICT PASS both | identical at 3,993,600 |
| Capricorn One | 12,000 | 4 of 4 SAME | 12,000 equal (0 odd) | 3,744,735 identical | 12,000 exact; 13,282,107 samples, 0 differing; PASS | identical at 3,744,735 |
| Workbench 1.3 | 6,000 | 4 of 4 SAME | 6,000 equal (0 odd) | 1,872,000 identical | 6,000 exact; 6,639,750 samples, 0 differing; PASS | identical at 1,872,000 |

Counters, every run: `fqw` 0; `ww` equals the F-line count (12,800, 12,000, 6,000); `stall none`; `clock-read failures 0`; no INVALID attempt. The 120-field keyboard-reset script (R0522 t7b): the four outputs SAME. **epsilon = 0 against the golden manifests and the Frozen Reference on all three titles.** Replays: 3,993,600, 3,744,735, 1,872,000 per run.

I also ran T-PICT-W on the branch (the poisoned window against HEAD's wiring, three titles): equal flip by flip and row by row (chains `4be2baf2c4716c47`, `864df0cdceb7dd1d`, `94c8e9d2640d11e7`).

## 4. The spec's per-commit obligation

Spec section 10: "Each commit leaves `verify` green." Gate 3 said only the final commit was proven. I ran `verify` on each of commits 2-8 in one clean clone (`git checkout`, incremental build directory, sequential, quiet host). History was not rewritten. For commits that stopped early I also ran `verify` again with the cause neutralised **in the working copy only** (and reverted), to see whether anything else was red; those lines are marked "scratch".

| # | commit | as committed: exit, PASS / FAIL | cause | with the cause neutralised in a scratch copy |
|---|---|---|---|---|
| 2 | `28bc0ef0` | **2**, 31,405 / 0 | `/bin/sh: Unterminated quoted string`: R0541's T-FA echo line in the `verify` block contains an apostrophe; `verify` stops there | echo text only (apostrophes and parentheses blanked): **exit 0, 31,500 / 0** |
| 3 | `4c16d9ff` | **2**, 29,865 / **1** | **A real assertion failure**: `check_denise_process_structure.sh` rule (18), "am_denise_t fields assigned outside am_denise.c: src/machine/am_cores.c(1)". The check's configuration view arrived in commit 4 (`e42eb5b0`), one commit after the code it must tolerate. The echo defect of commit 2 is also present | that check replaced by `true` and the echo text blanked: **exit 0, 31,492 / 0**, so these two are the only causes |
| 4 | `e42eb5b0` | **2**, 31,409 / 0 | the echo line again (a parenthesis) | echo text blanked: **exit 0, 31,531 / 0** |
| 5 | `434bce3d` | **0**, 31,639 / 0 | none (Gate 3 saw R0536 T10 and T11 fail from its own concurrent load; on a quiet host they pass) | n/a |
| 6 | `19af0c5f` | **0**, 31,781 / 0 | none | n/a |
| 7 | `ac2b824c` | **0**, 31,781 / 0 | none | n/a |
| 8 | `d518bfa0` | first run **2**, 31,685 / **1**; second run **0**, 31,816 / 0, `mutate_cores` 28/28 | first run: `[FAIL] T-LIVE-2: ... 329 forced full-queue waits (at least 330)`, in the outline-atomics quick variant, with a 169 us `rcm` finding on the same run. Second run green; mutant 14 was killed in it (it is race-dependent, which is why commit 9 added the check-build assert) | n/a |
| final | `dd5eb2a1` | **0**, 31,816 / 0 | | |

Classification. Commits 2 and 4 are red only because of a test-authoring defect in the `verify` block (echo text), fixed by a later commit; a scratch run past it is green. Commit 3 is red for a genuine reason beyond the echo: a frozen check was amended one commit late, against Gate 3's own rule "each amended frozen check landed in the commit that would otherwise have broken it"; commit 4 fixes it. Commit 8 is red once and green once: the cause is a flaky bound, treated as a finding of its own below. **The spec's obligation (every commit green) is therefore not met for commits 2, 3, 4 and, by a flake, 8; it is met for 5, 6, 7.** This does not touch the final tree. It is a deviation to be recorded; I make no recommendation to rewrite history. Nothing was left unverified.

### New finding: T-LIVE-2's bound of 330 is at the floor

The spec (T-LIVE-2) and the test ask for "at least 330 forced `fq` waits" on run B's 585-line step with the queue 256 deep. The arithmetic floor is 585 - 256 = 329. Measured, quick mode, idle host, on the final binaries: the default library 331 in 120 of 120 runs; the outline-atomics variant 331 in 79 of 80 runs and **330 in one**. In `verify` at `d518bfa0` it was **329 once, and failed**. T-LIVE-3 (bound 900) reads 915 or 916 in every run and has room. `verify` runs T-LIVE-2 in three variants, so the chance that a given `verify` fails on it is of the order of a percent or two on an idle host and higher under load. It is a test-authoring defect (a bound one above the arithmetic floor), not a defect in the mechanism, but the final tree carries it. **It should be fixed (the bound lowered to the floor with the reason stated, or the held worker made exact) before Gate 5 freezes the tests.** The spec's number also needs a one-line correction.

## 5. Frozen-test amendments beyond the spec's list

Read from `git diff d24ccda7 dd5eb2a1` of each file. "Where it lives" means the assertion is amended in its own file with an R0541 annotation, because a rule ratified in ADR-0079/0080 changed what it must say.

| amendment | what changed | confined to AM_CORES / OFF unchanged? | verdict |
|---|---|---|---|
| `tests/check_hash_coverage.sh` | strips preprocessor lines and `_Alignas(...)` from covered structs, reads a member declared in both configurations once | affects parsing only; every member of both forms must still be hashed or excluded by name, so ON adds obligations and OFF loses none | **ACCEPTABLE** |
| `tests/check_denise_process_structure.sh` | `cores_view off` applied to every file, so rules (1)-(18) read the OFF text exactly as before; ON rows (5)(9), (14), (18) added; `lock` and `lock_me` added to the reset exceptions | OFF rules unchanged in meaning. The two exception names do not exist in the OFF struct, so they excuse nothing there. Note: the comment above the field parser says "BOTH are read" but the OFF view reads only the OFF form (the ON form is read in the ON rows); wording only | **ACCEPTABLE** |
| `tests/check_component_observation.sh` | configuration view; rows (1)-(17) read OFF; new row (7c) requires the ON findings to be exactly 11 declared differences, each with its decision; R16 (a) loses the E-LPROF entries (commit 1, ADR-0079 D6.3) | OFF reading unchanged; (7c) is a closed list that fails on an undeclared finding and on a declared one that has gone | **ACCEPTABLE** |
| `tests/check_smp_barrier.sh` B1, B7, B11, B12 | the E-LPROF allowances removed (commit 1); B12's equality of `src/machine`, `include/aminds`, `reference` to the base now excludes **nine** R0541 files (`am_bus.h`, `am_cores.h`, `am_denise.h`, `am_machine.h`, `am_status.h`, `am_bus.c`, `am_cores.c`, `am_denise.c`, `am_machine.c`) and pins `check_component_observation.sh` by sha256 | the E-LPROF removals follow the ratified deletion. **B12's narrowing is a real loss of strength on the nine files**: B12 no longer sees any edit to them, including an OFF-visible one. The compensation is `off_preprocessed_identity.sh` (CS7, in `verify`): it requires the OFF preprocessed text of every unit and header to equal `09558f1d`'s, which is stricter than B12 for code and blind to comments, and the image identity at the freeze. Mutant M37 of R0536's runner (a comment appended to `am_denise.c`, killed by B12 on `main`) now **survives** (item 6) | **NEEDS FRANCESCO** for the B12 narrowing (low stakes: the instrument that replaces it is strictly stronger for behaviour); the rest ACCEPTABLE |
| `tests/check_smp_flip.sh` F1, F3, F5, pin of the R0539 declared patch | E-LPROF option removed from F1 and F5; the pin of `smp_rpi4.c.patch` updated; F3 compares the CMake base blob with R0537's `88848b33` hunks reverse-applied | follows the ratified deletion; the re-cut patch differs from the old one by one comment phrase and one term of the `#if` condition. F3 now needs commit `88848b33` in the git history (fails in a shallow clone), a dependence worth knowing | **ACCEPTABLE** |
| `releases/R0539_SMP_Flip/.../declared/src__hal__rpi4__smp_rpi4.c.patch` | the hunk re-cut without the line profile | as above | **ACCEPTABLE** |
| CMake frame guard `-Wframe-larger-than` | 15,325,000 under `AMINDS_MACHINE_CORES`, `4500000` otherwise | verified in the diff: the `else()` branch is the old line; the new figure is the old headroom (1.0094) on three ON machines | **ACCEPTABLE** |
| `R0519 test_paula_output.c` clock bound | `#ifdef AM_CORES` the bound is 20,000 x (256 / 2); the OFF text is the old line | the post-loop assertions (ring overflowed, `AM_ERROR_CAPACITY` returned, the unfinished record still resident) are untouched, so a larger bound cannot hide a missing overflow; measured 133,002 clocks against 2,560,000 | **ACCEPTABLE** |
| `R0532 test_window_copy.c` | under `AM_CORES` the hand-built bus gets a Denise whose oldest row carries the mark the timing describes | OFF text identical; the assertions are unchanged | **ACCEPTABLE** |
| `R0526 mutate_denise_code.sh` JT11, JT18 | anchors end on the new `#ifdef AM_CORES` line | the mutation is unchanged (the cursor's clear removed, or made unconditional); the runner builds the OFF form; 18/18 killed in `verify` | **ACCEPTABLE** |
| `tests/machine/test_disk_drive.c` pins (spec-listed) | two `sizeof(am_machine_t)` pins read 5,060,736 under `AM_CORES`; the `#else` branches (1,486,032) are byte-for-byte the old text | OFF unchanged | **ACCEPTABLE** |

No amendment weakens an OFF-path assertion in meaning, with the one reservation on B12 above, which Francesco should know about and may accept.

## 6. The four older mutation runners

Each run on the branch and, for comparison, on `main` (`d24ccda7`, same host). Where a runner stops at its first stale anchor, I ran the remaining mutants by id until every mutant had a status (the runner's `[ids]` argument), so each count below is complete.

| runner | on `main` (`d24ccda7`) | on the branch | what differs |
|---|---|---|---|
| R0539 `mutate_flip.sh` (93 mutants + the G6 group) | baseline passes; **93 of 94 killed, 1 runner error** (F7b) | baseline passes; **91 of 94 killed, 3 runner errors** (F1h, F5b, F7b) | **F7b** is stale on `main`, since `9ada3547` (2026-10-10, 78 s after `2c576e89` which reported "94/94"): that commit removed a duplicated annotation in R0123's `boot_sequence.md`, and F7b's anchor expects it twice. **F1h and F5b are R0541's**: their anchors name `AMINDS_LINE_PROFILE`, deleted in commit 1 (SPEC 8.2 names `check_smp_flip.sh` but not this runner). No mutant survived; three could not be built |
| R0536 `mutate_smp_bar.sh` (85 mutants) | baseline passes; **85 of 85 killed** | baseline passes; **82 killed, 1 SURVIVED, 2 runner errors** | **Not stale on `main`: Gate 3's "already stale before R0541" is wrong for this runner.** M29 and U17: anchors on `AMINDS_LINE_PROFILE` hooks (commit 1). **M37** (a comment appended to `src/machine/am_denise.c`, named B12) survives, the visible cost of B12's narrowing (item 5) |
| R0527 `mutate_paula_code.sh` (JP01-JP11), build dir with `r0519_scenario_*` | control passes; **11 of 11 killed** | control passes; **11 of 11 killed** | identical; JP08 killed by `test_paula_output` and the observation check, JP11 by `test_paula_output` and the Workbench exporter |
| R0532 `mutate_window_code.sh` (W1-W12, M-1..M-8), with T-PICT-W built from `main` as the base | **18 killed of 20 run**, M-4 and M-8 equivalents as declared | **18 killed of 20 run**, same | identical, and W1-W4 show the counts R0532 recorded (12,800/11,265/6,000; 11,701/7,805/5,474; 11,918/9,634/5,485; 12,800/11,265/6,000 differing flips) |

Needed board build directories: none (T-PICT-W and the Paula scenarios are host programs; the build directories came from the host `cmake` tree). Verdict on item 6: the two Paula/window runners are clean. `mutate_flip` and `mutate_smp_bar` have anchors broken by commit 1 (R0541's own), one stale anchor older than R0541, and one survivor. None of this is a mechanism defect; the runners should be repaired in a small release-local commit before the freeze, and M37 retargeted onto an edit that CS7 kills.

## 7. The `rcm` finding

**What D10.6 obliges.** The host reading rule: every Oracle and T-LIVE run records the worker's largest per-replay CPU time (`rcm`), and "a largest replay above Delta_lock_h / 1000 (100 us) is a finding", the host twin of D10.3's board rule. A finding is reported, not a pass (hence `oracle_cores.sh` exits 5). It is not a FATAL and not R-Q3-RETURN: that fires on a `FATAL cores-stall` on a legal program, and "a host `FATAL cores-stall` under this rule is a finding, never a timing artefact". Nothing in D10.6 says what to do with a finding beyond reporting it; the board consequence (Delta raised until the margin is at least 100) is D10.3's, for the K image's worst replay above 1 ms, and is R0542's.

**Measured, quiet host.** One Capricorn One run (12,000 fields, `refexport_cores`, CPUs 0-1, seed 1), `/usr/bin/time -v`: `rcm` **787,583 ns**; 3,744,735 replays (mean about 0.6 us); wall 1:12; minor page faults 310; involuntary context switches 1,180; `/proc/stat` steal **0 before and 0 after** (the cpu line's eighth field). The Oracle's six runs gave `rcm` of 1.93, 3.28, 3.20, 4.51, 0.83 and 1.94 ms, steal 0 before and after the whole script (Gate 3: up to 12.62 ms).

**Is it the replay?** I wrote a probe outside the repository: a pinned thread doing about 0.3 us of arithmetic in a loop and recording the gap between successive reads of `CLOCK_THREAD_CPUTIME_ID`, for 72 s, with **no replay code in it at all**. Result: 255,551,510 intervals, **max gap 2,347,833 ns, 164 gaps above 100 us, 2 above 1 ms, steal still 0**. So on this VM an arbitrary thread's CPU clock jumps by hundreds of microseconds to milliseconds with no work to account for, and the VM does not report it as steal. The host cannot resolve a 100 us per-replay cost; the finding is the VM's noise floor, as Gate 3 suspected, now with a control. The replays themselves are cheap (mean 0.6 us; `rcm_diag` 0.12-0.49 ms with ordinary jitter).

**Margin against Delta_h.** Against Delta_h = 1 s: Gate 3's worst 12.62 ms gives 79 x, my Oracle worst 4.51 ms 222 x, the single quiet run 0.79 ms 1,270 x. Against Delta_lock_h = 100 ms: 7.9 x, 22 x, 127 x. No run reached either deadline and no run was INVALID. The noise floor I measured on an idle host (2.3 ms) is about 426 x below Delta_h. A VM stall of 100 ms inside a critical section would be needed for a spurious `FATAL`; it would be classified by D10.6 (d), not hidden.

**Classification.** Not a Gate 4 acceptance issue: every output is exact, no deadline fired, logical liveness is proved by predicate (T-LIVE, T-STALL, the mutants), and the finding is reported as D10.6 requires. It is **partly an R0542 matter**: the figure that counts is the K image's worst replay on the A72, read against 1 ms. It is **also a question for Francesco**, because the ratified 100 us host rule cannot pass on this host and will make every Oracle run exit 5 here: whether to (a) accept exit 5 as the expected result on a VM and keep the rule as a reported finding (my recommendation, as it needs no change), or (b) amend D10.6's reading rule to compare `rcm` with a no-replay control gap measured by the same script. I would not change the threshold, only the reading.

## 8. Remaining checks

- `tests/check_cores_structure.sh`: CS1-CS10, **10 rules, 0 failed**, 1.25 s. `--selftest`: **9 of 9** planted defects caught by their rule alone (CS7 carries its own controls). Cosmetic: CS7's line prints its label twice ("CS7: [PASS] CS7: ...").
- `mutate_cores.sh`: **28/28 killed**, in `verify` at the final commit and again at `d518bfa0` (second run); the selftest's identity mutant passes all named tests. The earlier run at `d518bfa0` stopped before it, on T-LIVE-2.
- `tests/check_reference_frozen.sh`: `reference/` equals commit `8aa205e5` plus 2 corrections (`R0530_level_latch.patch`, `R0531_last_sector.patch`), 30 listed files. `reference/` not edited.
- `tests/verify_repository.sh`: ALL CHECKS PASSED.
- `docs/sources/verify_quotes.sh`: ALL QUOTATIONS PRESENT (117 checks). `verify_quotes_gate1.sh`: ALL QUOTATIONS PRESENT (367 checks).
- Also in `verify` at the final commit, confirmed in my log: the LITMUS line (200,000 empty records, 10,736,669 reads, the rows never trailed the records).

## Other notes

- Gate 3's account of the pre-existing leak is accurate: `check_smp_barrier.sh` and `check_smp_release.sh` leave `/tmp/r0539_unflip.*` files (about 8 per `verify`). My runs left 773 of them and four `r0536_mut.*` directories (from the runner errors above); I deleted exactly those created after my start time. Seven older ones, not mine, remain.
- No ROM, ADF or firmware byte is in this document. `reference/` and `docs/adr/` are unchanged by me.

## Verdict: ACCEPT WITH NOTES

The host half of R0541 does what it says. The default images are identical to the base's; `verify` is 31,816/0; the ON suite is 233/233; the Oracle holds at epsilon = 0 on all three titles including the 3,916 wrap-split fields; the 28 mutants die; the structural checks pass. Nothing I found shows a defect in the mechanism. The notes are about the tests around it.

**Before Gate 5 (repair, no decision needed):**
1. T-LIVE-2's bound of 330 is one above the arithmetic floor and failed once in `verify`; lower it with the reason, and correct the spec's number.
2. Repair `mutate_flip.sh` (F1h, F5b; F7b is older), `mutate_smp_bar.sh` (M29, U17; retarget M37), so both run to completion.
3. Optional tidy: CS7's doubled label; the "BOTH are read" comment in `check_denise_process_structure.sh`.

**Francesco must decide:**
1. **B12's narrowing** (item 5): accept that `check_smp_barrier.sh` B12 no longer compares nine `src/machine` and `include/aminds` files with the base, because CS7 (OFF preprocessed text against `09558f1d`) and the image identity replace it. Recommended: accept.
2. **The `rcm` reading rule** (item 7): accept exit 5 on this VM as expected (recommended), or amend D10.6's reading to use a no-replay control.
3. **The per-commit deviation** (item 4): commits 2, 3, 4 were red as committed (two echo defects and a check amended one commit late), and 8 was flaky. Record as a deviation, history untouched (recommended), or ask for another course.
