# R0563 - Gate 3 record on ADR-0023 Amendment A3 (2026-11-21): CC-41's representation in the new machine

- **Model in force:** Opus 5.5 (`claude-opus-5-5`), run as the `gate-new-mechanism-implementation` subagent on the coordinator's brief; his R7 (a) puts the release's Gate 3 on Opus (the rule 14 deviation recorded in the Release Document). Effort: `~/.claude/settings.json` reads `modelSettings."claude-opus-5-5".effortLevel: "high"`; the repository's `.claude/settings.json` carries no model key. No fallback observed.
- **Bounds:** ADR-0023 Amendment A3 as ratified 2026-11-21 (his words, as received: **"ratifico, tutte a (Recommended)"**, Q1-Q5 a), now in `docs/adr/0023-interrupt-backbone.md`; the specification `docs/gate1_rev3/spec_delta.md` (binding with A2's `docs/gate1/spec_rev2.md`); the blind review `docs/gate2_a3_blind_review_1.md` (C-1..C-8).
- **Branch** `r0563-gate3-a3` from `origin/main` `b44ecff7` (R0564 frozen), worktree `/home/francesco/aminds-build/r0563-gate3-a3-wt`. Build trees under `/home/francesco/aminds-build/` (`r0563a3-host`, `r0563a3-scratch/`), `TMPDIR=/home/francesco/aminds-build/tmp`, `nice -n 19`, `-j3`. The ROM and the ADFs were read in place; no ROM, ADF or frame byte is committed. No tag was created or pushed; the local tag `frozen-reference-r0563` is untouched.
- **Nothing was done on the board.** Bare-Metal Target Validation is Francesco's alone. Nothing was placed in `/home/francesco/aminds-target-images/`.
- Paths below are under `releases/R0563_Eon_Interrupt_Sampling/` unless they start with `/` or name a top-level directory; `evidence/` is `docs/gate3_a3/evidence/`.

## 1. Commits

| commit | what |
|---|---|
| `ab660442` | the merge of `origin/r0563-gate1-rev3` (A2's Gate 3 `d55e59aa` and A3's Gate 1-2 documents) into `origin/main` `b44ecff7`; four conflicts (section 2) |
| `9297708f` | step 0: A3 written into ADR-0023, RATIFIED, with his words; A3.6's annotations of A2's text; ADR-0033 annotated at both places (C-1); register rows R-IPL-STAMPS, R-STOP-BATCH, R-PERIOD1 |
| `224ee7fc` | tests first: `test_ipl_write_latency.c` (T7, T14's new form, T-EQUIV, RND4, RND5, the trace without `poll=`), `run_ipl_diff.sh` widened, `run_ipl_equiv.sh`, `check_ipl_text.sh` rewritten, the 13 `machine_wiring_is_sound` predicates; the fail-first evidence on A2's tree |
| `69bb3bab` | the change (spec 2): `am_chipset.h`, `am_chipset.c`, `am_machine.c`; the canonical-zero check added to T-EQUIV; the mutant runner for A3; C-7's evidence |
| `c6afab8e` | the pins, only after the serial Oracle passed: barrier pins, sizes, the declared hunks re-cut, B12, table (d); the evidence of C-4, C-5, the Oracle and Eon; the image recipe and the C-6 tools |
| `baa3af27` | verify's two R0563 echo lines without an unbalanced apostrophe (my bug, section 15). **The images and the verify are from this commit** |
| (this commit) | the record, the run sheet, the remaining evidence (mutants, cores Oracle, C-6, images, verify), the Release Document's status and the state file's R0563 row; and the two C-6 tools as they ran for section 14 (`c6_attrib.py`'s narrowed criterion, `c6_static_count.sh`'s `C6_REUSE`). These tools are registered in neither ctest nor verify and are not read by any image build |

## 2. The merge onto main and its conflicts

R0564 froze and merged first, so on `main` R0564 is the **ninth** layer of every frozen-identity chain and R0563 the **tenth**. The four conflicts are the stack's four (`releases/R0564_Disk_Menu/docs/stack_r0563_r0564/stack_record.md`, 2.1). The method was reused and the order reversed; no value was taken from the stack.
1. **CS7, `off_preprocessed_identity.sh`:** R0564's three header hunks first, then R0563's six machine hunks, strictly last. The files are disjoint. A dated note records the order and that R0563's "Was:" list was written on its own base.
2. **R0543's `mutate_default_flip.sh`:** both declared directories copied, R0564's (ninth) then R0563's (tenth).
3. **B12, `check_smp_barrier.sh`:** the union, R0564's three header rows first, R0563's rows after, with a dated note. **Every pin was re-derived from the merged tree's bytes: 18 of 18 equal.**
4. **The frozen view, `tests/r0542_frozen_view.py`:** R0563's layer is the TENTH and comes off first, then R0564's. R0563's `main.c` declared patch was **re-cut against main's `main.c`** (R0564's): `6403374a…` -> `42dc5073…`. Its +/- lines equal the original's and both hunks move by +1 line. The method (`git diff --abbrev=7`) reproduces `6403374a…` from `5d9acd2b` to `d55e59aa` byte for byte. Reverse-applied with zero fuzz it gives main's `main.c` exactly. R0564's patches are unchanged. **The pre-R0542 view** of `main.c`, `mmu.h` and the board CMakeLists has the same sha256 on main, on `d55e59aa` and on the merged tree.
- **Merged automatically and read:** `CMakeLists.txt` (R0563's targets and verify lines beside R0564's), `src/hal/rpi4/main.c` (main's text plus R0563's size hunk), `tests/check_cores_default.sh`, `tests/check_audio_lazy_structure.sh`, `tools/check_rpi4_boot_image.sh`. The state files and `CLAUDE.md` came from main (the A3 branch never touched them).
- **My error, recorded:** the first resolution of the frozen view lacked one blank line before `def pre_r0542`, the same slip the stack record notes. It was fixed before the merge commit.
- Later (`c6afab8e`) A3 moved the size figure again, so the frozen view's two R0563 patches were re-cut once more: `main.c` `42dc5073…` -> `d5f03a67…`, `mmu.h` `ce62760c…` -> `a4288cff…`. The view is still equal on main and here.

## 3. Step 0, the ratification's document edits (`9297708f`)

- **ADR-0023:** A3 appended after A2 (Gate 1 revision 4's text, headings demoted one level, nothing else changed), with "Decisions of Francesco (ratification, 2026-11-21)" (Q1-Q5 a) and a header note beside A2's.
- **A3.6's in-place annotations,** each as `> **[Amendment A3 to ADR-0023 (R0563, Gate 1 revision 3), RATIFIED by Francesco 2026-11-21 ("ratifico, tutte a (Recommended)").]**` at: A2.3 "Terms" t_w and s; D-A2.2; D-A2.4; D-A2.7; A2.5's "the same rule in the same functions" and A2.10's "both carry the same functions"; A2.9 items 5 and 7; A2.10's barrier sentence (10 annotations). Item 9 needs none. The draft numbers 9, 11, 12 (there is no item 10); recorded, not renumbered.
- **ADR-0033 (C-1):** "AMENDED IN PLACE by ADR-0023 Amendment A3" at both places (`:77-78` and after the START code block that follows `:108-114`): the chipset is no longer pointer-free (`den_rec` since R0518, unannotated until now; `ipl_clock_src` from A3), its only reader `ipl_note_write`, the START/VPOSR reasoning standing.
- **A3.6 item 12** (the new machine's header comments) is in the change commit (section 5).
- **Register** (SIMD Paths' register): R-IPL-STAMPS, R-STOP-BATCH, R-PERIOD1 (his Q4 a), each with owner and trigger as A3.9 states. A2's rows are unchanged.

## 4. Tests first (`224ee7fc`; `evidence/tests_first_a2_tree.txt`, re-run with the final sources in `evidence/tests_first_a2_tree_final.txt`)

`test_ipl_write_latency.c` is still ONE SOURCE BUILT TWICE. The new tree's checks read A3's representation and the Reference's A2's. The fail-first build (`-DR0563_A3_FAILFIRST`, never built by CMake) compiles the new tree's checks against **A2's new machine** (`ab660442`'s objects; its machine equals `d55e59aa`'s): `f_clock_src()` is NULL there and the window block begins at A2's `ipl_clock`.

| test | on A2's tree | on A3's | kind |
|---|---|---|---|
| T7 (five fields; the pointer survives `am_chipset_reset`) | 1 FAIL | PASS | fail-first |
| T14, the new tree's form (identity after init, `am_machine_reset`, the RESET instruction, every step; no tick writes the closed window, 4,000 ticks) | 5 FAIL (4,000 of 4,000 ticks write `ipl_clock`) | PASS | fail-first |
| T14, N-3 form (the Reference) | PASS | PASS | guard |
| T-EQUIV 1 (I1, N-3, ME, canonical zero, every step, the Reference) | PASS | PASS | guard (A2's own invariants) |
| T-EQUIV 2 (ME and canonical zero, every step, the new build) | PASS | PASS | guard |
| T-EQUIV 3 (lockstep equality, two coroutines) | PASS | PASS | guard (A3-5 must break it) |
| T-EQUIV 4 (the reset corner: `timing.cck + 3`) | 2 FAIL (A2 stamps 3, then retires) | PASS | fail-first |
| T-DIFF widened (RND4, RND5, the COUNT lines, `poll=` gone) | PASS | PASS | guard |
| T-TEXT rewritten | 10 FAIL | 34 PASS | fail-first |
| the 13 `machine_wiring_is_sound` | do not compile (no member `ipl_clock_src`) | PASS | fail-first |

- **Totals:** new tree 112 checks, 0 failures; Reference 101 checks, 0 failures; T-EQUIV 27 and 12 checks, 0 failures; T-DIFF byte-identical on T1, T2, T3, T6, T8, T13 and RND1-RND5 (993,209 step lines). The traces' sha256 on A3 equal those on A2's tree, case by case.
- **Non-vacuity:** RND1 425 steps with a window open and 103 handler entries; **RND4 700 slow-path polls while stopped** (D-A2.6, which the acceptance set never exercises); RND5 147 steps after a caller elapse with a window open; RND4 enters 43 interrupts.
- **T-EQUIV's lockstep:** each trace program runs on two machines in two `ucontext` coroutines, one harness context each (machine, dry-run machines, bus trace, random state). After every step boundary the two compare equal by the new build's machine equality, chip memory every 64th boundary and at the end (512 KiB a step otherwise), though their clock sources are two pointers (993,209 boundaries).
- **Spec 3.6:** `check_hash_coverage.sh` PASS with the new row; `check_audio_lazy_structure.sh` (a) unchanged and (d) amended (`am_chipset_state_equal` now 4 memcmp, was 3); the 13 predicate files found by the spec's grep (13 files; R0409's comment "all eight of them" was its own count and is noted where amended). Unchanged and passing: `test_machine_interrupts.c`'s amended 9, `test_copper.c:1571`, `test_agnus_skeleton.c:910`, R0530's three, R0559's `test_audio_lazy_diff` and `test_audio_lazy_equal`.
- **C-3, the precondition, re-grepped** (`am_chipset_tick(` with a clock other than `bus->timing`). The spec's three stand, and the re-grep adds three more:
  - R0559's `test_audio_lazy_diff.c:295` (`g_clk`) and `test_audio_lazy_equal.c:60` (a caller's `t`): no poll, so nothing reads a window; `ipl` only is hashed;
  - `tests/machine/test_audio_dma.c:2000`: a standalone bench, NULL, stamps 0;
  - **new:** `tests/machine/test_bitplane_dma.c:1872` and `tests/machine/test_machine_cia.c:738`: standalone chipsets, never attached (NULL); one tick each, no poll;
  - **new:** `docs/research/r0559_lazy_audio/evidence/tools/audio_diff.c:140`: a research tool kept as evidence, not built by CMake; no poll.

  The ticks with `&m.timing` (`test_machine_timed_bus.c:967`, `test_machine_boundary_poll.c:1221`, `test_machine_interrupts.c:1127`) pass the attached clock. The precondition is now stated in `am_chipset.h`'s field comment.
- **The watch item:** `releases/R0562_Core0_HAL/tests/host/test_digest_skip.c:238` copies the chipset into a byte snapshot and compares copies through `am_chipset_state_equal` (which skips the pointer). Nothing steps a copy, and the run's one machine gives both snapshots the same pointer anyway. Harmless; unchanged.

## 5. The change (`69bb3bab`; spec 2)

- `include/aminds/am_chipset.h`: `uint64_t ipl_clock` -> `const struct am_timing *ipl_clock_src` in the same place; `ipl_poll_cck` deleted; the order kept (`clx_merged`, the window, R0559's two fields last: `am_chipset.c`'s `_Static_assert` holds); the field block comment rewritten for A3, with the precondition (C-3); `am_chipset_ipl`'s and `am_chipset_ipl_polled`'s contracts annotated ("retires, stores nothing else"); `am_chipset_attach_clock` declared ("wiring; once, by `am_machine_init`; survives reset").
- `src/machine/am_chipset.c`: `am_chipset_attach_clock` (`am_memory_attach_timing`'s shape: NULL refused, not-initialized refused, the pointer stored); `ipl_note_write`'s merge test `ipl_hold_until == 0u` and its clock read `((ipl_clock_src != NULL) ? ipl_clock_src->cck : 0u) + L`, nothing else in the body; `am_chipset_ipl_at` unchanged (its text equals the Reference's); `am_chipset_ipl_polled` without its store; the reset without the two fields (the pointer not touched); the tick's per-CCK store deleted.
- `src/machine/am_machine.c`: the attach at the wiring site, beside `am_memory_attach_timing`, status checked; the poll (D-A3.4, Q1 a): `if (ipl_hold_until == 0u) level = ipl; else { A2's sample; am_chipset_ipl_at; am_chipset_ipl_polled }`, each status checked, the sample computed in the slow path only; group 3 hashes `ipl_hold_until` and the masks/olds only; the HASH-EXCLUSIONS row `am_chipset_t.ipl_clock_src - host pointer (wiring)`; `am_chipset_state_equal`'s third range split around the pointer (`k0`, `k1`, `den_rec`'s form).
- **Not changed:** `am_bus.c`, `am_bus.h`, `am_memory.c`, the HAL except its size pins, and **all of `reference/`** and `golden/`: `git diff d55e59aa HEAD -- reference golden` and `git diff ab660442 HEAD -- reference golden` are empty (the Reference is A2's corrected one, brought by the merge; the seventh patch's sha256 is still `6411b260…`). `check_reference_frozen.sh` reads "plus 7 correction(s)", T-REFGUARD passes and R0540's `reference_identity.out` is unchanged (verify, section 15).
- **Sizes** (host gcc 14.2, measured): `am_chipset_t` 600 -> **592** (`ipl_clock_src` @560, `ipl_hold_until` @568, masks @576, `aud_lazy_debt` @584); `am_machine_t` OFF 1,486,096 -> **1,486,080**; AM_CORES **5,060,736** unchanged; `am_bus_t` 216 / 544 unchanged. Exactly spec 4.3.

### 5.1 A finding of the tests, and what it changed (recorded)

The first mutant run found that **M6** (the Copper path does not note; it zeroes `ipl_hold_until` and the masks but not the olds) makes the two trees' traces differ, though both trees receive the same edit. The cause: A2's poll calls `am_chipset_ipl_polled` at every step, which re-canonicalises the olds; A3's fast path stores nothing, so they stay. The state is unreachable without the mutant (with no window open all four mask/old fields are zero: A2's own "canonical, for state equality"). **A3's fast path therefore relies on that canonical zero.** I added it to T-EQUIV (CANONBAD, in both builds, every step of every program). It holds on A2's tree and on A3's, and it kills M6 in both trees. This is a strengthening of spec 3.2's ME, recorded as mine.

### 5.2 My own errors, recorded

- `check_ipl_text.sh`'s wiring rule first looked for the attach inside `am_machine_init`, which is a one-line delegation to `am_machine_init_with_profile` (the wiring site's text). It failed on the correct tree; it now reads `am_machine_init_with_profile` and checks that `am_machine_init` delegates to it.
- T-EQUIV's first form printed the two clock-source addresses (ASLR: different every run); replaced by "two pointers". T6 and T8 drive the chipset without a step, so their one boundary is now their end (else T-EQUIV saw 0 steps).
- The fail-first evidence `tests_first_a2_tree.txt` was taken at `224ee7fc`, before the canonical-zero check and the wiring-rule fix; `tests_first_a2_tree_final.txt` re-runs it with the final sources: the same fail-first set (T7 1, T14 5, T-EQUIV4 2, T-TEXT FAIL, the 13 predicates do not compile).
- A first mutant-runner edit script failed on its own over-strict assertion and wrote nothing; it was re-run from a file. A first C-4/C-5 deletion removed the C-7 manifests after their evidence had been written (the digests and comparisons are in `evidence/c7_alpha_equality.txt`).

## 6. The structural check (T-TEXT, spec 3.4): 34 PASS

- `ipl_level_of`, `am_chipset_ipl_at`: equal bodies in both trees. `ipl_note_write`, `am_chipset_ipl_polled`: the Reference's body with exactly the three declared substitutions (merge test, clock read, deleted store) equals the new body.
- No `ipl_clock` and no `ipl_poll_cck` identifier in the new tree's `src/` and `include/` (comment-blind); the Reference still carries both.
- `am_chipset_tick` assigns no `ipl_` field. `am_chipset_attach_clock` declared once, defined once, called once (in the wiring site).
- **The pointer's scope (C-1):** `ipl_clock_src` only in its declaration, `am_chipset_attach_clock`, `ipl_note_write` (the declared read: a NULL test and `->cck`, no other member) and `am_chipset_state_equal`'s offsetof/sizeof; the HASH-EXCLUSIONS row once (raw text).
- The poll: first after `cpu_word_cycles = 0u`, the test `ipl_hold_until == 0u`; the slow path A2's sample, the read, the retire (M14). The Reference's poll keeps A2's form. A2's other checks unchanged (the constant, the three note sites, the stamps, the one `am_bus_elapse`).

## 7. Mutants (`tests/host/mutate_ipl_write_latency.sh`; `evidence/mutants_final.txt`)

**R0563 MUTANTS: PASS** (the final run on the pinned tree, after every test change; `evidence/mutants_final.txt`). M0 passes in both trees (main, equiv and the trace comparison). **All 20 mutants are killed.**
- **A2's 14, in both trees, each by the cases A2's runner names:** M1, M2, M3, M4, M5, M6, M7, M8, M9, M11, M12, M13, M14, M15. M10 stays withdrawn (A2's G2 C-8 (d)). The new tree's forms where it lacks a field: M8 deletes the reset's five window lines; M12 makes the read store into `ipl_hold_until`; M13 makes the merge test compare `ipl_clock_src->cck`; M15 leaves the clock unattached. M4, M9 and M14 are A2's edits at the poll's new indentation. M15's new-tree form is killed by T14 (the identity) and much else; M6 now also by T-EQUIV 1 and 2 (the canonical zero, section 5.1).
- **A3's six, the new tree only** (the Reference build unedited and passing, as it must):

| mutant | the edit | predicted killers (spec 3.5) | measured | prediction |
|---|---|---|---|---|
| A3-1 | the fast path always `ipl` | T1 T2 T3 T10 T13 | T1 T2 T3 T10 T11 T13, T-DIFF on 9 cases | met |
| A3-2 | the test `ipl_hold_until <= timing.cck` | T1 T2 | T1 T2 T10 T11 T13, T-DIFF on 9 cases | met |
| A3-3 | the slow path without its retire | T13, T-DIFF:RND1, T-EQUIV1 | T2, T-DIFF on T1 T2 T3 T13 and RND1-5 | **not met: T13, T-EQUIV1** |
| A3-4 | the merge test `!= 0` | T4 T13 | T8 T13 T-EQ, T-DIFF on T2 T8 T13 RND4 RND5 | **not met: T4** |
| A3-5 | `am_chipset_state_equal` without the pointer skip | T-EQUIV3 | T-EQUIV3, T-EQ | met |
| A3-6 | the clock read `cck + 1` | T1 T3 | T3 T5-T10 T13 T-EQUIV4, T-DIFF on 11 cases | **not met: T1** |

  The three predictions not met are recorded, not hidden (spec 3.5: "the killers listed are predictions"). A3-3's T-EQUIV1 could never be met: T-EQUIV1 runs in the Reference build, which a new-tree-only mutant does not touch. Without the retire a window's masks stay non-zero, so the invariants checked in the new build (ME, canonical zero) still hold; the trace comparison sees it at once. Each of the three is killed by other cases.
- **The first run's own finding, the runner's change:** the M6 trace divergence (section 5.1) appeared in a preliminary run taken while I was still editing the test. That run's verdicts are not the record; the final run above is.

## 8. C-7: alpha(A2) against A3, before any re-pin (`evidence/c7_alpha_equality.txt`)

alpha(A2) is `d55e59aa` archived with only `line_barrier`'s group 3 edited (the two `LH` dropped; the diff is in the evidence). The complete AMBAR2 stream (88-byte records, `--barrier-groups`), through a FIFO into sha256sum:

| run | A3 = alpha(A2) | = the reviewer's | F, S, END |
|---|---|---|---|
| T7(b) | `227aa4b7…` | yes | equal (manifest `ef63c0d6…` both) |
| *Spooky Town* 18,500 | `f420020d…` | yes | equal, END `3b92cdef…` |
| *Eon* 5,700 | `cefbcb1d…` | yes | equal, END `51e1dc48…` |
| *Workbench 1.3* 6,000 | `9d98b8a4…` | yes | equal, END `afad6b6d…` |
| *Capricorn One* 12,000 | `30c8ad5e…` | yes | equal, END `c2ef45e2…` |
| *State of the Art* 12,800 | `fa49574a…` | yes | equal, END `6bbc5170…` |

**The cores schedule** (`refexport_cores`), run cheaply on T7(b) and *Eon* only: A3 = alpha(A2) (`7cad53b9…`, `2285e44e…`), F/S/END equal. The four long titles were not run on the cores schedule. **VERDICT: C-7 PASS.**

## 9. The Oracle at epsilon = 0

- **Serial** (`oracle_r0563.sh`, `evidence/oracle_serial.txt`): **R0563 ORACLE: PASS**. *State of the Art* 12,800, *Capricorn One* 12,000, *Workbench 1.3* 6,000 (each also equal to `golden/`, END equal), *Spooky Town* 18,500 (20,472,562 samples) and *Eon* disk A 5,700. Frames and audio: VERDICT PASS, 0 rows and 0 samples differing; the F lines equal the corrected Reference's. The build identity printed is `224ee7fc…-dirty`: the build was configured before the change was committed. Its `src/` and `include/` are `69bb3bab`'s (committed unchanged from that working tree).
- **Cores** (`oracle_r0555.sh`, one title at a time; `evidence/oracle_cores_*.txt`): **"ORACLE R0555: epsilon = 0 ... every check holds" on all four titles**: *Workbench 1.3* 31 PASS, *Capricorn One*, *State of the Art* and *Spooky Town* 26 PASS each, 0 FAIL (the counts of A2's own Gate 3). Each exits 5 because of the host-only `rcm` FINDING (the worker's largest per-replay CPU time: 1.6 to 5.8 ms here, against the reading rule's 100 us). It is R0557's and R0563 A2's same reading: a host-scheduling quantity, run while the mutants, the image builds and C-6 shared the host. The cores runs' frames and audio are exact against the Frozen Reference, and the serial run's files are byte-equal prefixes of the cores run's.
- **`golden/` is not regenerated** (the Reference did not change). The goldens, the 70 F lines and the three END totals are unchanged.
- ***Eon*** (`eon_script_check.sh`, `evidence/eon_host_check.txt`): **R0563 EON: PASS**. The two trees print the same; the wolf part switches at field 4913 with late 0; the main loop's head is reached in every field of 4400-4409.

## 10. The pins (`c6afab8e`), after the serial Oracle

| pin | before -> after | what else was checked |
|---|---|---|
| R0522 `test_board_hash.c` AMBAR2 | `04f939eb…` -> `227aa4b7…` | manifest `ef63c0d6…` unchanged |
| R0559 `r0559_copper_barriers.golden` | D: value 1 `e5a37eb0…` -> `bd5d7c96…`, value 5 `17cf45f4…` -> `b51e9df0…`; A: value 1 `0239e3fb…` -> `1c65ad7c…`, value 5 `ab255632…` -> `0c20a372…` | values 2-4 and 6-9 unchanged (compared column by column) |
| R0562 `r0562_barrier_chain.golden` | the chain digest (column 4) on all 7 lines (`run_b` `a323270a…` -> `e57c5642…`, ...) | fields, barrier counts and F-line digests unchanged |
| R0526 `ref/reentry_r0563.txt` (+ its sha256 in `run_reentry.sh`) | `bars=` of A `10cdb15a…` -> `94c78125…`, B `56f75fbd…` -> `e0afd563…`, Z `71f96d4f…` -> `7c098d93…` | everything but `bars=` equals HEAD's pin |

A grep for the old values finds them only in "Was:" comments. The spec's grep (`grep -rln "\.golden\|barrier" --include=*.sh --include=CMakeLists.txt`) finds no other barrier constant. The sizes and the declared hunks are section 2 and the commit message: CS7 PASS; B12 19 rules, 0 failed (the machine's `am_chipset.c` `7474e9cc…`, `am_chipset.h` `4a8ad55d…`, previous values on their lines).

## 11. The whole ctest (host, `r0563a3-host`, the pinned tree before its commit)

**348 run (13 disabled by configuration), 345 PASS at the first run.** The 3 failures are all host-timing ones under `ctest -j3`: `smp_barrier_unit` (T10/T11, the capture grammar's threading; A2's and R0557's records name it), `cores_wake_lat` (p90 2.2 ms under load) and `r0542_bf_e2e` (the cores run's BF compared 3,098 of 3,099). **All three PASS when re-run alone** (`ctest -R`, the host quiet). Every pin moved here passes in ctest: `board_hash`, `r0559_audio_copper`, `r0562a_chain` and `r0562a_diff_*`, `denise_reentry`, `disk_drive`, `cores_default` (CD3's board builds), `r0559_audio_loop_split`, `cores_mutants`, `ipl_write_latency*` (the four and `_equiv`).

## 12. C-4: slow-path polls (`evidence/c4_slow_path_counts.txt`)

A scratch, never-committed copy of `69bb3bab` with counters in the poll and in `ipl_note_write`. Its F/S/END lines equal the uninstrumented build's (both titles).

| run / phase | fields | slow-path polls | **of them stopped** | level-changing notes | Copper notes |
|---|---:|---:|---:|---:|---:|
| *Spooky Town*, whole (18,500) | 18,500 | 106,770 | **0** | 106,770 | 0 |
| fields with steps >= 69,000 (stopped all field) | 192 | 444 | **0** | 444 | 0 |
| period-1 fields 314-392 | 79 | 250 | **0** | 250 | 0 |
| of them stopped all field | 39 | 87 | **0** | 87 | 0 |
| t = 10 (251-500) | 250 | 1,284 | **0** | 1,284 | 0 |
| t = 120 (5751-6000) | 250 | 1,305 | **0** | 1,305 | 0 |
| fields 0-6099 (the reviewer's run) | 6,100 | 46,554 | **0** | 46,554 | 0 |
| *Eon* disk A, whole | 5,700 | 58,375 | **0** | 58,375 | 0 |
| *Eon*, steps >= 69,000 | 43 | 215 | **0** | 215 | 0 |

**The reviewer's prediction, exactly** (46,554; 0; 0; 1,284; 1,305). **No slow-path poll while the CPU is stopped**: on these titles the stopped path is always the shipped poll, so A3.5's cost bound is the measured one and the spec's finding does not arise.

## 13. C-5: the host A/B per phase, REPORT-ONLY (`evidence/c5_host_ab_per_phase.txt`)

`field_time.c`, `taskset -c 3`, 10 interleaved rounds, minimum ns per field; base = `main` (R0564 shipped), A2 = `ab660442`, A3 = `69bb3bab`; load 0.98-1.43.

| phase (*Spooky Town*, 6,100 fields) | fields | A2 | **A3** | prototype A3 |
|---|---:|---:|---:|---:|
| steps >= 69,000 (stopped all field) | 111 | +4.10 % | **-2.11 %** | -1.86 % |
| period-1 fields 314-392 | 79 | +3.29 % | **+1.00 %** | +1.13 % |
| of them stopped all field | 39 | +4.63 % | **+0.45 %** | +0.65 % |
| of them the others | 40 | +2.13 % | **+1.48 %** | (+1.55 %) |
| t = 10 (251-500) | 250 | +1.74 % | **-1.33 %** | -1.14 % |
| t = 120 (5751-6000) | 250 | +1.34 % | **-1.77 %** | -1.43 % |
| steps < 20,000 | 3,087 | -0.66 % | -1.41 % | -1.35 % |
| whole (context) | 6,100 | +0.16 % | -1.56 % | -1.37 % |
| *Workbench 1.3*, 2,000 fields | 2,000 | +1.11 % | **-2.54 %** | -2.29 % |

**Read:** A3 is inside the prototype's range in every phase; no stopped or period-1 figure is near A2's order (+3 %), so there is no finding. The negative figures where both machines do the same work are code layout, as the spec says; this is not a criterion (C-5 (a)). A2's column reproduces the investigation's figures within about 0.4 points. A2 and A3 step the same number of times in every field (6,100 and 2,000 of them).

## 14. C-6: the static criterion on the delivered F images (`evidence/c6_static_counts.txt`)

`tests/target/c6_static_count.sh c6afab8e b44ecff7` with `tests/target/c6_attrib.py`, on the F images as first built from `c6afab8e` (byte-identical to the delivered ones from `baa3af27`, section 16). For every delivered F image: the A3 image is rebuilt with `-g` from a git archive of `c6afab8e`, with the delivered configuration. **Its kernel8.img is byte-identical to the delivered kernel (4 of 4).** The base (`main` `b44ecff7`, R0564 shipped) is built by the same recipe, name and diskette; its `-g` build is byte-identical to its build without `-g` (4 of 4). Both ELFs are disassembled and counted by DWARF attribution (the investigation's `attrib.py` method).

| criterion (spec 5.1) | A3 | base | verdict (each of the 4 images) |
|---|---:|---:|---|
| 1. the poll's fast path | **3** | 3 | PASS |
| 2. `enter_one_cck.part.0` | **2,796** | 2,796 | PASS |
| 2. window stores in `enter_one_cck.part.0` | **0** (and 0 instructions of `ipl_note_write`/`am_chipset_ipl_at`/`_polled`/`_attach_clock` there) | - | PASS |
| 3. `am_bus_cpu_cycle` | **208** | 208 | PASS |
| (context) `guest_run_kickstart.constprop.0` | 1,920 | 1,845 | the out-of-line slow path; the prototype's 1,920 |
| (context) the derivation in `enter_one_cck` (`derive_ipl` + `ipl_level_of`) | 75 | 75 | A2 factored the loop into `ipl_level_of`; same count |

The poll's fast path, as read off the delivered *Spooky Town* image (the same on the other three):
```
A3   8f590: ldr  x1, [x19, #736]    ; am_machine.c:496 machine_step   (ipl_hold_until)
     8f594: strh wzr, [x19, #784]   ; am_machine.c:440 machine_step   (cpu_word_cycles = 0: the step's, not the poll's)
     8f598: cbnz x1, 90248          ; am_machine.c:496 machine_step   (-> the slow path)
     8f59c: ldrb w0, [x19, #172]    ; am_machine.c:497 machine_step   (ipl)
base 8f548: ldr  w0, [x19, #168]    ; am_chipset.c:1001 am_chipset_ipl (initialized)
     8f54c: strh wzr, [x19, #760]   ; am_machine.c:427 machine_step   (the step's)
     8f550: cbz  w0, 8f874          ; am_chipset.c:1001 am_chipset_ipl
     8f554: ldrb w0, [x19, #172]    ; am_machine.c:489 machine_step   (ipl)
```
- Criterion 4: R0559's `r0559_audio_loop_split` PASSES in the ctest of section 11. It builds the shipped F configuration and the S1 configuration from the tree and reads GCC's own lsplit record.
- Criterion 5, the budget as built: **+0 instructions per stopped step and +0 per colour clock** on the no-window path. A2's per-step and per-CCK stores are gone; the request stamp (`am_bus_cpu_cycle`, 208 with it) and the end stamp remain (R-IPL-STAMPS).
- **VERDICT C-6: PASS on every delivered F image.**
> **[Annotated by D-A3.8 (A3.3), the addendum to ADR-0023 Amendment A3 (R0563), RATIFIED by Francesco 2026-11-21 ("a: ratifico (Recommended)"); 2026-11-21.]** *The counts passed and the structure did not: on A3 as sat `enter_one_cck.part.0` had the base's 2,796 instructions in a different layout (`check_cck_structure.sh` SC1: 456 instructions in changed regions), and rule L failed on *Spooky Town* (boot 1). From D-A3.8 on, `check_cck_structure.sh` is the criterion (report-only in verify, his Q2 b); this C-6 verdict stands as what it measured, counts.*
- **My own errors here, recorded.** (1) The tool's first criterion counted `ipl_level_of` as a window function. It is the derivation, so the first run "failed" on 71 instructions that the base holds under `derive_ipl`. I narrowed the criterion to the window's functions and report the derivation beside it. (2) **I edited `c6_static_count.sh` and `c6_attrib.py` while the first run was still going.** bash re-read the changed file, and the run ended in a syntax error after building and identity-checking all four pairs (`evidence/c6_first_run_interrupted.txt`). The final counts come from a re-run with `C6_REUSE=1`, a mode I added: it reuses the first run's build directories (the same archives; each A3 kernel was re-compared with the delivered one) and the first run's base `-g`/no-`-g` identities, which I wrote to marker files from that run's PASS lines.

## 15. verify on a clean clone

A `git clone --no-hardlinks`, detached and clean, with the local Reference tags present; `cmake -DCMAKE_BUILD_TYPE=Release`, `flock -x /home/francesco/aminds-build/.timing.lock nice -n 19 cmake --build build-verify -j3 --target verify`, nothing of mine beside it (`evidence/verify_summary.txt`).
- **Attempt 1 (`c6afab8e`): stopped, VERIFY_EXIT=2, my bug.** It stopped after R0563's Reference test with `/bin/sh: 1: Syntax error: "(" unexpected`. The T-DIFF echo text I wrote for verify held one apostrophe ("CPU's") and parentheses, which the Makefile shell reads. Both new echo texts were reworded (`baa3af27`), and all 762 command lines of the verify target were syntax-checked with `sh -n` before attempt 2. It is not a host-load flake and is not counted as one.
- **Attempt 2 (`baa3af27`), 15:27-16:29: VERIFY_EXIT=0. 33,888 `[PASS]` lines, 49,497 lines, 0 lines beginning `[FAIL]`** (log sha256 begins `01b88eeb0dcc4cc5`, not committed). No host-load flake fired, so no A/B was needed.
- **Read from the log:**
  - `check_reference_frozen` "plus 7 correction(s)"; R0563 T-REFGUARD PASS ("seven patches");
  - R0563's test 112 checks in the new tree and 101 in the Reference, 0 failures; T-DIFF, T-TEXT and T-EQUIV PASS;
  - T-REENTRY PASS;
  - B12 19 rules, 0 failed; CS7 PASS; `check_cores_default` every rule holds; R0559's structure PASS;
  - R0536 T10 PASS; T-WAKE-LAT `real` p90 125 ns; `test_bf_e2e` 14 checks, 0 failures.
- **The count:** R0564's freeze verify had 33,568 PASS, and A2 with R0564 (the stack) 33,827. This tree has 33,888, +61 over the stack: A3's new and rewritten checks (T14's wiring form, T-EQUIV in both builds, RND4/RND5 and their non-vacuity, T-TEXT's 34 lines where A2 had 26), not itemised further.

## 16. The board images and his skip rule

`tests/target/build_r0563_a3_images.sh baa3af27` (a clean clone; the output is copied to `evidence/images_baa3af27.txt`): **R0563 A3 IMAGES: ALL CHECKS PASS**. The images were first built from `c6afab8e`; after the verify fix (section 15) they were rebuilt from `baa3af27`, so that the images and the verify come from one commit. **The four F kernels and the Eon kernel are byte-identical between the two commits** (the board build does not read the root CMakeLists, and an F kernel carries no commit id), so section 14's counts, taken on `c6afab8e`'s F images, are counts of these very bytes. The three H kernels differ (their banner carries the commit id). Each image's configure lines, name, diskette and ` disk-menu=on` are checked (H: `board-hash=on id=baa3af2756d5…`); `tools/check_rpi4_boot_image.sh` 41 PASS each (`g_machine` 5,060,736); R0564's T-ID identity form against the shipped recipe at `a2b1e900` (rebuilt here, `a0c8f9dc…` = `kernel8-r0559-shipped.img`) PASSES on every F image; every `config.txt` is the source's with only `kernel=` changed plus the first comment line; `SHA256SUMS` (relative paths) and each folder's `SHA256SUMS` check. `build-r0563a3-cmp` (`refexport_new --version` = `baa3af27…`) is kept in `/home/francesco/aminds-build/r0563-a3-images.build/` for the H rows' `board_compare`.

| boot | folder | kind | title | sha256 |
|---|---|---|---|---|
| 1 | `kernel8-r0563-c1-f-spooky/` | F | Spooky Town | `cc4d656a24f738d095bb11445b8bf4fb5d268f3d2a0cf9251e1f5b5065fc6b1a` |
| 2 | `kernel8-r0563-c2-f-sota/` | F | State of the Art | `e5d493823f3c9143c320598e4a1b9107d6bc6b493498f81fbb2abac59fa4815e` |
| 3 | `kernel8-r0563-c3-f-capricorn/` | F | Capricorn One | `ed67b9e68f8c62982a939a6bb029a4c75ae1fafa1c45649acd11d6e8d0f5b683` |
| 4 | `kernel8-r0563-c4-f-wb13/` | F | Workbench 1.3 | `140034eb154469f8af3c71f84526573f79f86266bcd9248c9bf5f6174b7d0c1e` |
| 5 | `kernel8-r0563-c5-h-sota/` | H | State of the Art | `e2b12f403512d514c7a6330f7c69bfc14b684ecca4ef44b5ef10e185634d2bd9` |
| 6 | `kernel8-r0563-c6-h-capricorn/` | H | Capricorn One | `d80fabec74d02a5e890a45b4e5dd612a31705f2818c894a229e57a5a6cad9cde` |
| 7 | `kernel8-r0563-c7-h-wb13/` | H | Workbench 1.3 | `0377a49fdc8beadaa49bb9ec22708514830fe5abe996d919390042295d72edab` |
| - | (build dir only) `build-r0563a3-x-f-eon` | F, **not delivered** | Eon disk A | `168fe35bf125dd0c9e59f2b11d069b6270b6b970988e2d7d0032b37df7fadf99` |

**His skip rule** ("quando sul PC le immagini sono identiche saltiamo il test sulla board"), title by title:
- ***Eon*: its row is REMOVED.** Version passed on the board: the stack image of the joint sitting's boot 1 (`19ac5311`, R0563 A2's machine), his "usccelli, lupo e cambio disco ok", "titolo EON sì, musica e immagine insieme". On the PC, A3 equals that machine:
  - all 5,700 F lines (each field's frame and audio hash) and END `51e1dc48…` equal alpha(A2)'s, A2's machine but for the barrier hash (C-7);
  - END `51e1dc48…` is the stack's own Eon END (stack record section 8);
  - the A3 machine and A2's each equal the same corrected Reference frame for frame and sample for sample (both Oracles), so they equal each other;
  - the wolf part still switches at field 4913, late 0.

  The image is built (above) but not delivered.
- ***Spooky Town*: the row stays** (rule L, always).
- ***State of the Art*, *Capricorn One*, *Workbench 1.3*: their rows stay.** Their only board passes are on machines without R0563 (R0559 shipped; R0564's sitting). R0563 changes them on the PC: field 4008, field 219, 68 fields of audio (A2's Gate 3). A2's machine, equal to A3 on the PC, never ran them on the board: the joint sitting's H rows were not run. Both F and H stay, as in A2's sheet. The sheet offers boot 4 (F *Workbench 1.3*) as a possible skip beside boot 7, as the stack's sheet did; **the choice is his.**
- **The run sheet:** `docs/gate3_a3/run_sheet.md` (Italian): 7 boots; no probe image and no rule-L criterion on a probe image (R-DM-PROBE-L).

## 17. For Francesco (and the main session)

1. **The sitting:** `docs/gate3_a3/run_sheet.md` (Italian), 7 boots. The kernels are in per-kernel folders in `/home/francesco/aminds-build/r0563-a3-images/`, each with its `config.txt` and `SHA256SUMS` (his layout of 2026-11-21). **Nothing is in the delivery directory**; the main session places them.
2. **The skip rule removes *Eon*'s row**, and only it. The other three titles keep F and H; boot 4 (F *Workbench 1.3*) is offered as his choice.
3. **What decides A3 is boot 1, rule L on *Spooky Town*.** On the host and in the board compiler's code, the stopped-CPU step is the shipped machine's (3-instruction poll, `enter_one_cck` 2,796, no per-CCK store, 0 slow-path polls while stopped). The executed-step residual (R-IPL-STAMPS) remains. Its PMU delta is an estimate for the record, not a criterion.
4. **A strengthening of the spec, mine:** T-EQUIV also checks A2's canonical zero (no window, all four mask/old fields zero). The M6 mutant showed A3's fast path relies on it (section 5.1).
5. **The spec's predictions that did not hold, recorded:** A3-3's T13 and T-EQUIV1 (T-EQUIV1 could not hold for a new-tree-only mutant), A3-4's T4, A3-6's T1; every one of those mutants is killed by other cases. The spec's "13 files" for C-2 and its three C-3 harnesses: the predicate count holds; the re-grep adds three private-clock harnesses, all standalone or never polled (section 4).
6. **Carried, unchanged:** R0536's mutant runner (run by name only) still lacks R0564's declared directory on `main` (the stack fixed it only on its own branch, `0a4fcc6a`) and R0555's, R0558's and R0562's (older, the stack record 2.3). I did not widen it (smallest correct change); R0563's own entry stays. R0563's open items from A2's Gate 3 stand (C-10's *Workbench 1.3* host cost: A3 reads -2.5 % against the shipped machine on this instrument, report-only; R-DNHIST-REF, R-A36-REFCOMMENTS, R-REF-IMG-SIZE; the local tag).
7. **`CLAUDE.md` item 1 and `DISK_MENU_MILESTONE_STATE.md` were not edited** (the coordinator's). `SIMD_PATHS_MILESTONE_STATE.md`'s R0563 row and the Release Document's status were.
8. Gate 4 owes the board, Gate 5 the freeze; neither is the session's. **Nothing is merged to `main`.**
