# R0546 *Flip Core* - Gate 3, part C: the level-1 fix of finding B1-HANG, annotation A-2, the images and run sheet of the repeated sitting (b), every host proof, deviations, open items

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`), the `gate-new-mechanism-implementation` subagent, as Francesco's Q10 sets Gates 2 and 3 (Concurrent Release Protocol rule 13). Settings read, not assumed: `.claude/settings.json` carries no model pin; the invoking brief names the model; no fallback was observed. **Normative, in authority order:** Manifest v2.1; ADR-0084 (RATIFIED 2026-10-15) with its note of 2026-10-31 and annotation A-2; ADR-0056 D7 with its annotation of 2026-10-31; the Release Document; `specs/flip_core.md` (11, 12, 13). **The board was not touched; no sitting was simulated.** The repeated sitting (b) is Francesco's alone: its run sheet is `docs/run_sheet_b2.md`. Nothing is frozen and nothing is merged to `main`: Gate 5 is a separate step.

**Branch.** `r0546-gate3`, worktree `/home/francesco/projects/r0546-gate3-wt/`, from `efa09f56`; the project directory stays on `main` and nothing was committed there. ROM and ADFs were read in place (CMake, `refexport_new`); no ROM, ADF or firmware byte is in the repository. Scratch work ran in `/home/francesco/projects/r0546-partc-scratch/` (outside every work tree, deleted at the end); the images are in the git-ignored `build-r0546-b2/`. The `reference/` tree was not touched.

## 1. His decisions, as received (2026-10-31)

- **"u09 si l'ho interrotta io"** - recorded in `docs/gate4_lottery.md`, section "The u09 question, closed". The capture reaches t = 75 like its neighbours (the reading's "ends at t=30" was a recording error, now recorded); u09 is taken out of the count, the conservative reading; the verdict is unchanged (Fisher 1/24,310 without it, 1/43,758 with it).
- **"R0546: correzione D9; poi release per il livello 2"** - as it was put to him: R0546 adopts **level 1**, D9's change, no wait hook in the publication's clean (`am_fb_rpi4_fc_publish_closing`) only, every other caller keeping it; **a separate later release takes level 2**, no audio hook inside any framebuffer clean in every image including the shipped one, with an audio measurement sitting; level 1 needs an annotation of ADR-0056's "every wait feeds the FIFO" rule (D7), which his words approve.

## 2. The commits

| commit | content |
|---|---|
| `cccd1de1` **C1** | **The fix** (`src/hal/rpi4/am_fb_rpi4.c`): `fb_clean_lines_nohook` and its call in `am_fb_rpi4_fc_publish_closing` move from `#ifdef AM_CORES_FLIP_DIAG_NOHOOK` (D9's diagnostic macro) to `#ifdef AM_CORES_FLIP_CUT`, with the product comment; `am_fb_rpi4.h`'s comment on the publication corrected in place (same line count). **ADR-0056 D7 annotated** where it lives. **Two new release-local tests:** `tests/host/check_publish_clean.sh` (static, six rows over five configuration views, eight mutants) and `tests/host/run_publish_nohook_test.sh` + `test_publish_nohook.c` (the real driver on the host, one mutant) |
| `8ca283b1` **C2** | **ADR-0084:** the note of 2026-10-31 (the finding's closure, the diagnostic options' fate), **annotation A-2** (the new firmware's numbers) with its pointer in D11, Amends row 16 (ADR-0056 D7). **A-2 applied:** `AM_FC_PHASE_US` -4907 -> **-6112** (`smp_flip_ctx.h`). `build_flip_images.sh` reads back from each ELF A-2's phi on F, G, M and, on F, the publication's clean without a wait-hook call (`am_fb_rpi4_init`'s hook kept) |
| (this commit) **C3** | documents only: this report and its evidence, run sheet (b2) in Italian, `tests/target/bench_images_r0546.txt` (the new table), the finding's Addendum 5, the lottery's u09 record, the Release Document |

**The source diff of part C** (`git diff efa09f56 8ca283b1 -- src`): 3 files, 24 insertions, 12 deletions; the code is two directive lines (`#ifdef AM_CORES_FLIP_DIAG_NOHOOK` -> `#ifdef AM_CORES_FLIP_CUT`, twice) and one constant (`AM_FC_PHASE_US`); the rest is comment. No other `src/` file, no `CMakeLists.txt` (so the declared CMake patch and its pin in `tests/r0542_frozen_view.py` are unchanged), nothing in `src/machine`, `include`, `tools`, `third_party` or `reference`.

## 3. The fix, and why it is the smallest correct change

- **Where:** the publication's clean only. `fb_clean_lines_nohook` is `fb_clean_lines`' loop with the hook's counter and call removed: the same `dsb sy` before and after, the same `dc cvac`, the stride reloaded from `g_clean_stride` at every step. Its one caller is `am_fb_rpi4_fc_publish_closing`. The init clear and the flip's clean (`fb_clean_lines`) and the two mailbox spins keep the hook. ADR-0084 D4.7 holds: the clean and its terminal `dsb sy` still precede the stamp and the release-store.
- **In which images:** every image with the cut at the marker (`AM_CORES_FLIP_CUT`: F, and the diagnostic and lottery kernels built from this tree). **Not in G, M or the calibration image** (flip core, no cut), nor in any flip-off image: their source view is unchanged, and they are byte-identical to their pre-part-C builds (section 4, rows 4.3-4.4). The brief named "every image with the cut" and "images without the flip-core cut must stay byte-identical"; the cut-off flip images' publication clean, which never stopped (M to t = 260, D3 to t = 265), keeps its hook. A one-line widening would change that; it is not made (Manifest 6.5).
- **The form:** D9's own function, renamed nothing, its guard changed. The alternative of a new hook-less mode flag or a parameter to `fb_clean_lines` would touch the two other callers' code; the guard alone does not.
- **What it is proved to be:** F built with the fix alone (C1, A-1's numbers) is **the lottery's X00 kernel byte for byte, kernel8.img and ELF, except its 13-character name** (7 bytes; `r0546-lot-x00` replaced by `r0546-bench-f` on X00's side gives `cmp`-identical files): the code that ran clean at eight placements is the code shipped to sitting (b2), plus A-2's constant.

## 4. The proofs (every one run; outputs in `docs/gate3_part_c_evidence/`)

| # | proof (SPEC 13) | result |
|---|---|---|
| 4.1 | **The static check of the fix** (new) `check_publish_clean.sh --selftest` | **P1-P6 PASS** at C1 and at C2 (`c2_check_publish_clean.out`): in view F the publication calls `fb_clean_lines_nohook` and never `fb_clean_lines`; the no-hook clean names no hook and calls nothing; in every view `fb_clean_lines` calls `g_wait_hook` once, is called from `am_fb_rpi4_init` and `am_fb_rpi4_flip` only, and `g_wait_hook` is called (guarded) at exactly three sites; in M, CAL, C and OFF no no-hook clean exists and the publication (M, CAL) keeps `fb_clean_lines`. **8/8 mutants each fail their own row.** Run on the unfixed source (`efa09f56`), it fails P1, P2 and P4, as it should |
| 4.2 | **The behavioural host test** (new) `run_publish_nohook_test.sh` | the real driver, `-Wall -Wextra -Werror`: **with the cut the publication of one 512 x 2,560-byte buffer calls the wait hook 0 times; without it, 20 times** (1,310,720 / 64 / 1,024); both publish; the mutant (the clean switched back in the cut build) **KILLED** (20, not 0) (`c2_run_publish_nohook_test.out`) |
| 4.3 | **What the fix alone changes** (C1, `cccd1de1`) | `c1_images_vs_before.out`, `c1_build_flip_images_calFGM_cccd1de1.out` (ALL CHECKS PASS): **F *State of the Art* = X00 except the name** (above); **cal, G and M are byte for byte, kernel8.img and ELF, their pre-part-C builds** (cal `8b1a25e2...` and G `d1ca7990...` as part B's table at `14cceab0`; M `9fb7d93a...` as built here at `efa09f56`) |
| 4.4 | **OFF identity** (13.7; `off_identity.sh 8ca283b1`, R0541's method, 17 rows, the shipped Kickstart image included) | **OFF IDENTITY OK: 17 rows** (`c2_off_identity_8ca283b1.out`): every flip-off image built from `8ca283b1` is `cmp`-identical to the base `62c53946`, kernel8.img and ELF (the `pin` row: kernel8.img alone, the pre-existing C4 defect O-6, as before) |
| 4.5 | **The machine diff** (12.1) and the rule script's machine check (12.4) | `git diff 62c53946 8ca283b1 -- src/machine include reference third_party tools` **empty**; the 22 changed `src/hal` files are all declared (`build_flip_images.sh`); `flip_sitting_rule.git_machine_check("8ca283b1")` **holds** (`c2_machine_check.out`) |
| 4.6 | **The image recipe end to end** (13.10, 13.11, 13.12, 13.3) `build_flip_images.sh 8ca283b1 build-r0546-b2` from the clean clone's copy | **ALL CHECKS PASS, 45 PASS lines, one NOTE** (`c2_build_flip_images_8ca283b1.out`): every image under `-Wall -Wextra -Werror`; the witnesses present and absent; `check_rpi4_boot_image.sh` (41 PASS each; F `.bss` 9,081,640 bytes); **F1-F10 and the F-rule `--selftest` (25 mutants) on F x3, G and cal** (static chain 688 bytes; cal census empty); **W9 (`check_den_worker.sh` kind C, 9 rules, `--selftest` 18) and `check_cores_board_structure.sh` (10, `--selftest` 16) on F x3 and G**; **the read-back:** A-2's phi materialised 3 times, A-1's 0 times, 0x2ee0 0 times on F x3 and G; on F x3 `am_fb_rpi4_fc_publish_closing.constprop.0` holds 1 `dc cvac` and **0 register branches**, `am_fb_rpi4_init` 1 (its hook kept); **X = S byte for byte**; **H (A-Q5 b):** R0544's recipe at `62c53946` HASH IMAGES OK, and H at `8ca283b1` equals it after the 40-hex id is normalised on both titles. The NOTE: the calibration image is not the image sat (part B's D-B3, unchanged) |
| 4.7 | **S and H unchanged** | the S and H images' kernel8.img and ELF sha256 are **identical to part B's table** (`14cceab0`): the control and the Oracle boots use the same bytes as on 2026-10-15 |
| 4.8 | **T-CUT** (13.6) | at C1's tree (`c1_flip_cut_tests.out`): **every expectation holds** - the unit cases; cut on, five buffers: every publication equal row by row to the independent reference (mismatch 0), `mix` 0, `cdrop` 0, R0528's Form C chains on the three titles (`6eae654487e52c53`, `864df0cdceb7dd1d`, `94c8e9d2640d11e7`), the same with six buffers; cut off: `mix` 1,074 = the independent wrap-span count on *State of the Art*, 0 on the others. **At `8ca283b1`, from the clean clone: every expectation holds again** (`c2_flip_cut_tests_8ca283b1.out`), and SPEC 6.3's mutants: **6/6 KILLED** (`c2_flip_cut_mutants_8ca283b1.out`) |
| 4.9 | **The explorer suite** (13.2) | at C1's tree (`c1_flip_cells_tests.out`; `smp_flip_cells.h` unchanged since part A): **ALL R0546 CELL TESTS PASS** (T-EXPLORE, T-SENSE, T-RANDOM, T-MUT, T-THREADS with ThreadSanitizer, T-TIMED). **At `8ca283b1`, from the clean clone: ALL R0546 CELL TESTS PASS again** (`c2_flip_cells_tests_8ca283b1.out`) |
| 4.10 | **The mailbox's one owner** (13.5) `check_flip_mbox.sh --selftest` | **M1-M8 PASS, 10/10 mutants** (`c2_check_flip_mbox.out`) |
| 4.11 | **The driver accessors** `run_fb_flip_core_test.sh` | every case as declared (`c2_fb_flip_core_test.out`) |
| 4.12 | **The grammars** (13.4) | `check_flip_log_grammar.sh --selftest` passes; `old_grammars_on_flip.sh` passes (the four old checkers, real capture and its flip twin) (`c2_*grammar*.out`) |
| 4.13 | **The reading scripts** (13.9) | `flip_sitting_rule.py --selftest`: **49 cases**, both readers agree (`c2_flip_sitting_rule_selftest.out`); `flip_cal_reading.py --selftest` passes (`c2_flip_cal_reading_selftest.out`). `mutate_flip_rules.sh` is not re-run: neither reader nor the runner changed since part B's last run of it (`git diff e70eb6d1 8ca283b1 -- flip_sitting_rule.py flip_sitting_rule_2.sh mutate_flip_rules.sh` is empty; 28/28 there) |
| 4.14 | **The speedup tool's readability** (the brief) `planned_captures_dryrun.sh` | R0544's `speedup_reading.py`, unedited, on R0543's committed captures rewritten into the planned shape: **V1-V4 and V6 hold, READING: UNAMBIGUOUS**; both rule readers read the planned shape and agree (row 10, exit 0) (`c2_planned_captures_dryrun.out`). Not a result: R0543's numbers renamed |
| 4.15 | **Host `verify` on a clean clone** (13.1) | **green on a clean clone of `8ca283b1`** (`git clone --no-hardlinks`, detached, status clean; `cmake -B build-verify -S . -DCMAKE_BUILD_TYPE=Release && cmake --build build-verify -j3 --target verify`, `TMPDIR` in the scratch directory): **exit 0, the final `=== RESULT: ALL CHECKS PASSED ===`, in one run; 47,110 lines and 32,264 `[PASS]` lines**, the same counts as part B (`14cceab0`) and the lottery round (`2adf46ba`); the 20 lines that print `[FAIL]` are the mutant runners' quoted expected failures, each on a `[KILLED]` or `[info]` line (`c2_verify_8ca283b1_summary.out`). It includes every frozen check that reads `src/hal/rpi4` (`check_component_observation.sh`, `check_interlace_gating.sh`, `check_smp_*`, `check_cores_default.sh`, `check_cores_options.sh`, the 7c/7d runners) |
| 4.16 | **The Oracle at epsilon = 0** (13.8) | **R0541's `oracle_cores.sh` on the clean clone's build (`refexport_cores` built there): epsilon = 0 on the three titles, 31 `[PASS]`** - the serial and cores runs SAME (manifest, rows, audio, barriers), the F lines equal the golden manifests (12,800 / 12,000 / 6,000), `oracle frames` and `oracle audio` of the cores run against the Frozen Reference exact on every field (VERDICT PASS), two cores runs with different delay seeds identical at every barrier, `fqw` 0, the /KBRST case SAME - **and the `rcm` FINDING of D10.6 reported (exit 5), exactly as at part B and at R0543** (host scheduling of the worker's CPU-time clock, 0.5-4.9 ms here) (`c2_oracle_cores_8ca283b1.out`). The machine cannot have moved: the machine diff is empty and the host build compiles no `src/hal/rpi4` unit. **The 3,200-field host export** with the H boots' tools (`build-r0546-b2/build-r0544-cmp/refexport_new`): 3,200 F lines on each title, **equal to the first 3,200 F lines of `golden/<title>/manifest.txt` on all three** (`host_export_3200.out`) |
| 4.17 | **PROTO P4** (13.13) | `p4_reading_null.py 1000 300` output **byte-identical** to the committed `p4_reading_null.out` (fixed seeds) (`c2_p4_reading_null.out`) |
| 4.18 | **The diagnostic options, OFF and refused by default** | `check_diag_options.sh`: **DIAG OPTIONS OK, 30 rows**; `check_lot_options.sh`: **LOT OPTIONS OK, 23 rows** (`c2_check_*_options.out`): the computed default refuses them, the shipped and F recipes build without them |
| 4.19 | **`-Werror`** | every image of 4.3 and 4.6 built under the global `-Wall -Wextra -Werror`; the two host tests of 4.1-4.2 and 4.11 under `-Wall -Wextra -Werror` |
| 4.20 | **The repeat/drop figures for run sheet (b2)** | `flip_cal_reading.py measure` and its Perl second reader, **byte-identical on all ten readings** (`measure_new_firmware.out`); section 6 |

## 5. Annotation A-2, as applied

From the repeated calibration of 2026-10-17 on the new firmware (`docs/gate4_restart_reading.md`; O2, X = steps 8-9, valid, no stop; his step-0 word "ho visto Mi aspetto A, B, 2, 3, 4, senza il 5."), by D11's rules, Q7 (a):

| number | A-2 | A-1 (old firmware) | in the product |
|---|---|---|---|
| *N* | 5 | 5 | `AM_FB_RPI4_FC_NMAX` 5, unchanged |
| *J* | 3,112 us | 1,907 us | reading only |
| *s_max* | 3,112 us | 2,000 us | reading only |
| *L_max* | 7 | 4 | reading only (span 2 <= 7: O2) |
| ***phi*** | **-6,112 us** (-3,000 - 3,112) | -4,907 us | **`AM_FC_PHASE_US` -6112** (read back from every F and G ELF) |
| *n_1* | 100 | 100 | unchanged |
| `H_guard` | 1 ms (2 x 14 us) | 1 ms (2 x 17 us) | unchanged |
| `L_late` | 10,000 us (P / 2) | 10,000 us | unchanged |
| F3's `fanc` | printed, not bounded | the same | unchanged |
| `mode=` | O2 | O2 | unchanged |
| the hold | reply + 41 ms | the same | fixed by D4.5, not set here |

**Subject to his veto** in run sheet (b2)'s box, before he boots. Under O2, `L_late` is P / 2 and F3's `fanc` is not bounded, so nothing else in the product derives from *J* or *L_max*; *phi* sets latency only.

## 6. The repeat/drop figures shown to him (D9.7, A-Q4 (b)) - not measured at A-2

No capture exists with A-2's numbers. The figures in run sheet (b2)'s box are those measured **on the new firmware with the cut on and D9's change**, said there in plain words to be measured at other numbers:

| capture | numbers | window | cdrop + fdrop + frep / cuts |
|---|---|---|---|
| D9 `logs/r0546_g1_d9_sota.log` (2026-10-17) | D2's: *phi* 0, `H_guard` 12 ms | the whole run, t = 0-255 s | **957 / 12,770 = 7.49 %** |
| | | the finale, t = 220-255 s | **135 / 1,753 = 7.70 %** |
| | | t = 0-100 s (truncated for comparison) | 310 / 5,008 = 6.19 % |
| X00-X07 `logs/r0546_lx0{0..7}_sota.log` (2026-10-31) | A-1's: *phi* -4,907 us, `H_guard` 1 ms | t = 0-100 s (x04: 105 s) | 6.13 % to 7.84 % each; **2,871 / 40,314 = 7.12 %** together; **the finale is not covered** |

`throttled` 0 and `fifo_empty_drains` 0 on every one of these captures. Both readers byte-identical on all ten readings.

## 7. The images of the repeated sitting (b) (built from `8ca283b1` into `build-r0546-b2/`; `tests/target/bench_images_r0546.txt`)

| boot | arm | directory (under `build-r0546-b2/`) | name | diskette | kernel8.img bytes | kernel8.img sha256 |
|---|---|---|---|---|---|---|
| 1 | F | `build-r0546-f-sota` | `r0546-bench-f` | `State of the Art (Spaceballs).adf` | 933076 | `adc969dca5dd9404d705374051e3fc9f2c07b420c20a846a7bd51e87bb953d4f` |
| 2 | F | `build-r0546-f-capricorn` | `r0546-bench-f` | `Capricorn One (Cydonia).adf` | 933060 | `10a821b3697ee4cac21e00749844cb451eb7795d6dc79b375aa3570b909a15c8` |
| 3 | F | `build-r0546-f-wb13` | `r0546-bench-f` | `Wb13_1.adf` | 933028 | `5564ebd95517f447b117c139e699264527ec6ef5192eaec41c8999cabf21cb85` |
| 4 | S | `build-r0546-s-sota` | `r0546-bench-s` | `State of the Art (Spaceballs).adf` | 913188 | `fc7da63a968b54069d55257d9538b97fb9edfd9646858cae1007bfddd083db6d` |
| 5 | S | `build-r0546-s-capricorn` | `r0546-bench-s` | `Capricorn One (Cydonia).adf` | 913180 | `3da90bee416a0b10764b0a31ccd8379de61c7d80d00cf38d5ad5c4dd5242423c` |
| 6 | S | `build-r0546-s-wb13` | `r0546-bench-s` | `Wb13_1.adf` | 913140 | `9d6e494e612f68c0f81b49dc3f9525556b36f11b23c1e0b6b5283dac95ed5e51` |
| 7 | H | `build-r0544-h-capricorn` | `r0544-bench-h` | `Capricorn One (Cydonia).adf` | 941928 | `77eecaf5953300301adb6d27a913729927fb876183c53a179de75525e957f08b` |
| 8 | H | `build-r0544-h-wb13` | `r0544-bench-h` | `Wb13_1.adf` | 941896 | `32443646899412bdc7749188b432dc6499e671f927a9c8854213253ca62c96f7` |
| 9 (opt.) | G | `build-r0546-g-sota` | `r0546-bench-g` | `State of the Art (Spaceballs).adf` | 933068 | `f1605adc1c3ef2fac4d33e407615eeff082fe7afbf0b6ee7b6fdc0f41b41eef3` |

The F, G and S images carry the ROM's bytes and live only in the ignored build directories. The H images' banner carries `board-hash=on id=62c539464045b701b1499b4ab0c6c9ef67e50bfe`; the comparison tools for the H boots are `build-r0546-b2/build-r0544-cmp/`. The F images keep part B's name and banner (`r0546-bench-f`): they are told from the 15 October kernels by their directory, their sha256 and the capture's `started (... phi=-6112 ...)` line; the run sheet says so and lists `phi=-4907` in an F boot's `started` line as a wrong kernel, a boot to repeat (as run sheet (b) listed "il kernel sbagliato" among the repeats). The measurement boot (M) is not re-run (it succeeded at (a)); the calibration image is not a sitting image.

## 8. Run sheet (b2)

`docs/run_sheet_b2.md`, in Italian, in `run_sheet_b.md`'s structure: what changed since 15 October (the fix, the new firmware already on the card - `start4.elf` of 6 October, sha256 `560ead37...`, no `armstub*.bin`, `config.txt` from `main` - A-2, the new directory); **the A-2 box for his veto**; **the repeat/drop box with the figures of section 6, said to be measured at phi 0 or with A-1's numbers, not at A-2**; the nine boots (eight plus the optional G) with paths, sizes and sha256 and new capture names `r0546_c1_...` to `r0546_c9_...` (the 16 October captures keep theirs); what to watch at t = 75; D12.4 quoted exactly (checked word for word against the ADR) with the plain explanation; his end questions (the `firmware_same` question now names the 17 October calibration's firmware; "come prima" means as with R0543); and that sitting (b2) is also the milestone's acceptance reading (R0544 A4 b).

## 9. Deviations (each also to be told to Francesco)

- **D-C1 The fix's scope is the cut-on images, as the brief and the source view put it**, not every image with the flip core: G and M keep the hook in their publication's clean (section 3). His words ("no wait hook in the publication's clean only") do not mention the cut; the brief does, and the evidence is cut-on only. A widening to `AM_CORES_FLIP` is one line, his call.
- **D-C2 The diagnostic and lottery kernels built from this tree now carry the fix.** `AM_CORES_FLIP_DIAG_NOHOOK` changes nothing any more; D1-D7, DA, DR and the U kernels built from `cccd1de1` on no longer call the hook from the publication's clean, so `build_diag_images.sh` and `build_lot_images.sh` would fail their identity checks if run at this commit. **They are not re-run here and not edited**: they record the kernels built at `2adf46ba` and before, which remain reproducible byte for byte from those commits (the level-2 release's instrument). The options stay OFF and refused by default (4.18); their removal is the freeze's (ADR-0084 note of 2026-10-31).
- **D-C3 A first C1 image build was stopped by me** and its output discarded: I edited `build_flip_images.sh` in the work tree while that run was reading it (bash reads a script as it runs), which could have corrupted the run after the F arm. It was re-run from a copy of the script as committed at `cccd1de1`, kept in the ignored `build-r0546-partc-tools/`; the final images were built from the clean clone's own copy. A second slip of the same kind: my chained runner first called the recipe with an output directory that did not exist yet, the recipe failed at once (it writes nothing outside its out-dir: checked, no `/build-*` was created), and it was run again with the directory made.
- **D-C4 The u09 record corrects the 2026-10-31 reading** ("its capture ends at t=30") instead of editing it: the sentence is kept as written and the correction stands beside it.
- **D-C5 `mutate_flip_rules.sh` is not re-run** (4.13): the readers and the runner are unchanged since `e70eb6d1`, after which it killed 28/28.
- **D-C6 The F images keep part B's name** (`r0546-bench-f`, R0539's equal-length rule, and the rule script and speedup reading expect it); the run sheet tells them apart by directory, sha256 and `phi=-6112`.
- **D-C7 The synthetic captures** inside `flip_sitting_rule.py` and `planned_captures_dryrun.sh` still print `phi=-4907`: they test the readers, which do not judge *phi* (FG4 only requires it constant); they are not edited.

## 10. Test-authoring findings, recorded

1. **The interrupted C1 build** (D-C3): a process error, not a test defect; recorded because its partial output existed for a few minutes in `docs/gate3_part_c_evidence/` and was replaced by the re-run's.
2. `c1_images_vs_before.out`'s first version split the image-table rows on spaces and printed fragments of the diskette names in place of the hashes (the names hold spaces); it was regenerated with a regular expression over the 64-hex fields before anything was read from it.
3. My first wording of the source comment (before C1 was committed) said the stop happened "at all ten code placements read"; with u09 out of the count by his word that number is not exact, and the comment now says "in every code placement the layout lottery's U arm ran", as the ADR texts do.

4. **A sentence of ADR-0084's note, committed in C2, was wrong and is corrected in C3:** it said the first sitting (b) "was not read (D12.4 row 1 was never reached as an outcome)". A hang is D12.4 row 1, a STOP with a finding, never repeated; the note now says so and that the new sitting runs a different image by his decision, so it is not a repeat of the stopped boot.

## 11. Open items

- **OC-1 The repeated sitting (b) is Francesco's** (Bare-Metal Target Validation, not performed): eight boots plus the optional G, `docs/run_sheet_b2.md`; before boot 1 he may veto annotation A-2's numbers. After it the session runs `board_compare_exit.sh` on the H captures, both rule readers with `statement.txt` transcribed from his words and `--commit 8ca283b1 --speedup`, and reports; it is also the milestone's acceptance reading (R0544 A4 b).
- **OC-2 The failing access is unnamed** - the level-2 release's open residue (finding Addendum 5 E3). Level 1 removes the one call site where the stop was seen; the same hook runs inside other long waits in every image, the shipped one included.
- **OC-3 The diagnostic options' removal** (`AMINDS_FLIP_DIAG`, `AMINDS_FLIP_LOT`, their units and refusals (21)-(22), `AM_CORES_FLIP_DIAG_*`) and the declared CMake patch's re-cut are freeze-time steps (D8.5, D16.2), with part B's OB-4.
- **OC-4 D-C1's scope** (G and M keep the hook) is stated for his eye; no change is proposed.
- **OC-5 u09's meaning**: his words and the capture can be read two ways (D-C4, the lottery record); nothing depends on it, so he is not asked again unless the orchestrating session wants to.
- **OC-6 Part B's open items still standing:** OB-3 (T-CUT's nbuf = 2 comparison), OB-4 (the freeze's work), OB-5 (the release-local checks' registration in `verify`, now also `check_publish_clean.sh` and `run_publish_nohook_test.sh`), OB-6 (O-1 `fL`, O-4 `.bss`, O-6 the `pin` defect, O-9), OB-7.
- **OC-7 The ledger** in `COMPONENTS_ON_CORES_MILESTONE_STATE.md` on `main` is the orchestrating session's to update (the brief); nothing was written on `main`.
