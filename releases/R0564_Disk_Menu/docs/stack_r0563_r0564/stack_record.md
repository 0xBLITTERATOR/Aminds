# The stack of R0563 and R0564: record (2026-11-18)

- **Model in force:** Opus 5.5 (`claude-opus-5-5`), run as the `gate-new-mechanism-implementation` subagent on the coordinator's brief. Configured effort: `~/.claude/settings.json` reads `modelSettings."claude-opus-5-5".effortLevel: "high"`; the repository's `.claude/settings.json` carries no model key. No fallback observed.
- **His decision, verbatim** (2026-11-18, asked whether to sit R0563 and R0564 separately, 8 + 5 boots, or stacked in one sitting of about 10 boots): **"a: pila unica (Recommended)"**. The option's text, as the coordinator gave it: R0564 on top of R0563; verify, Oracle, T-ID and images redone on the host; one sitting; on *Eon* the wolf head and the menu's disk swap checked together, as R0559 and R0562 A were (branch `stack-r0559-r0562a`, the precedent).
- **The two releases**, both through Gate 3 on the host, neither frozen: **R0563** (ADR-0023 Amendment A2, CC-41, a Reference correction), `origin/r0563-gate3` at `d55e59aa`; **R0564** (ADR-0086 and Amendment A1, the Disk Menu), `origin/r0564-gate3` at `fb4e35bb`. Common base `debbe2be` (R0563 itself sits on `main` `5d9acd2b`, whose code, tests and tools equal `debbe2be`'s: `git diff debbe2be 5d9acd2b -- src include tests tools CMakeLists.txt reference` is empty).
- **Branch** `stack-r0563-r0564` (pushed; not merged to `main`), worktree `/home/francesco/aminds-build/stack-r0563-r0564-wt`. Build trees under `/home/francesco/aminds-build/`, `TMPDIR=/home/francesco/aminds-build/tmp`, `nice -n 19`. The ROM and the ADFs were read in place; no ROM, ADF or frame byte is in the repository. The tag `frozen-reference-r0563` stays local (not pushed).
- **Nothing was done on the board.** Bare-Metal Target Validation is Francesco's alone. Nothing was placed in `/home/francesco/aminds-target-images/`.

## 1. Commits

| commit | what |
|---|---|
| `85780abe` | the merge of `origin/r0564-gate3` onto `origin/r0563-gate3`, the four conflicts resolved, R0564's `main.c` declared patch re-cut (sections 2, 3) |
| `0a4fcc6a` | R0536's mutant runner copies R0564's declared directory (section 2.3) |
| `19ac5311` | the sitting's image recipe `tests/target/build_stack_r0563_r0564_images.sh`. **The verify, the Oracle, T-ID and the images are all from this commit** (code identical to `85780abe`) |
| (later commits) | evidence, this record, the run sheet, `tests/host/stack_eon_identity.sh`; documents and a test script only |

## 2. The merge and its conflicts

`git merge --no-ff origin/r0564-gate3` on `origin/r0563-gate3`. The ten files both releases change: four conflicted textually, six merged automatically and were read.

### 2.1 The four textual conflicts

Each was the same shape: both releases, written on the same base, claimed the last layer of the same frozen-identity mechanism. Resolved as the union in stacking order: R0563 first (the lower release), R0564 on top.

1. **`releases/R0541_Denise_Core1/tests/host/off_preprocessed_identity.sh` (CS7).** R0563 applies its six machine-file hunks last; R0564 applies its three input-header hunks last. The files are disjoint (`am_bus.h`, `am_chipset.h`, `am_machine.h`, `am_bus.c`, `am_chipset.c`, `am_machine.c` against `am_packet.h`, `am_input_bridge.h`, `am_input_port.h`), so neither patch needs a re-cut. R0563's loop comes first, then R0564's; one copy of the tree extraction and the preprocessor helper; the echo names both. A dated note says R0564's "Was:" list was written on its own base.
2. **`releases/R0543_Cores_Default_Flip/tests/host/mutate_default_flip.sh`.** Both added their declared directory to the copy list as "the ninth layer". Both are copied; R0564's note says it is the tenth on the stack.
3. **`tests/check_smp_barrier.sh` (B12, `R0549_PINS`).** R0563 moved the machine's and the Reference's `am_chipset` pins, the manifest and the README, and added the Reference's `am_bus`/`am_machine` files and the seventh patch. R0564 added its three headers. The files are disjoint; the table is the union, R0563's rows first, with both comments and a dated stack note. **Every pin was re-derived from the stacked tree's bytes: 18 of 18 equal** (no pin needed a new value).
4. **`tests/r0542_frozen_view.py` (the pre-R0542 view).** Both declared a NINTH LAYER that comes off first, each with a `main.c` patch. On the stack the order is forced: R0564 sits on R0563, so **R0564's layer is the TENTH and comes off first**, then R0563's. `pre_r0542` takes R0564's patch off, then R0563's, then R0559's and the rest, unchanged. R0564's `main.c` patch had to be re-cut (section 3). Its board-CMakeLists patch is unchanged: R0563 does not edit that file.

### 2.2 The six automatic merges, read

- `src/hal/rpi4/main.c`: **the merged file equals R0564's `main.c` with R0563's declared hunk applied (`patch -F0`), byte for byte** (`evidence/declared_recut.txt`).
- `CMakeLists.txt` (root): R0563's test targets and verify lines and R0564's sit on separate lines; verify's two DEPENDS lines carry each release's targets.
- `tests/check_cores_default.sh`: R0563's CD4 figure (1,486,096) and R0564's CD1 layer and CD7 exemption, on separate lines.
- `tests/check_audio_lazy_structure.sh`: R0563's four rows in table (d) of `tests/` and R0564's four in table (d) of `src/`, separate tables.
- `tools/check_rpi4_boot_image.sh`: R0563's OFF bound and R0564's `ks_disk_swap` pattern, separate lines.
- `SIMD_PATHS_MILESTONE_STATE.md`: R0563's row and R0564's R-PRES-FULL row, separate lines.

Before committing, on the stacked tree: `check_smp_barrier.sh` 19 rules 0 failed, `check_cores_default.sh` every rule holds, CS7 PASS.

### 2.3 A gap found on the stack: R0536's mutant runner

`releases/R0536_Barrier_Instrument/tests/host/mutate_smp_bar.sh` is run by name only (neither verify nor ctest). It copies the tree to scratch and requires the unmutated copy to pass first. **On the stack it failed B11 on `main.c`**: R0564's declared directory was not in its copy list, so the view of `main.c` was None. R0564's Gate 3 amended R0543's runner but not this one, so the gap was R0564's own; fixed where it lives (`0a4fcc6a`).

**A second, older failure remains, and is not the stack's:** with the fix, the unmutated copy still fails B11 on the board CMakeLists, because the runner has never copied R0555's, R0558's or R0562's declared directories. **R0563's own tree fails identically** (`evidence/r0536_runner.txt`, three runs). Not widened here (smallest correct change); recorded for the main session. The unmutated `check_smp_barrier.sh` on the full tree passes (19 rules, 0 failed, in verify).

## 3. R0564's declared patch, re-cut (`evidence/declared_recut.txt`)

R0564's record requires it: "the new declared patches must be re-cut by any later commit that edits `main.c`, the board CMakeLists or the three changed headers".
- **The method, reproduced first:** `git diff --no-index` from `debbe2be`'s `main.c` to `fb4e35bb`'s, with git's two header lines dropped and the paths set, gives R0564's committed patch `e75eb445…` byte for byte.
- **The re-cut:** the same method from R0563's `main.c` (`d55e59aa`) to the stack's: **`fdb19525…`** (was `e75eb445…`). Reverse-applied with zero fuzz to the stack's `main.c`, it gives R0563's `main.c` exactly. Its `+` and `-` lines equal the original's; of its 24 hunk headers, the first is unchanged and 23 move by +2 lines (R0563's size paragraph lies between hunks 1 and 2). The pin in `R0564_DECLARED` moved, with the old value kept on the line.
- **Unchanged:** R0564's board-CMakeLists patch and its three header patches; all of R0563's declared patches.
- **The pre-R0542 view** of `main.c`, `mmu.h` and the board CMakeLists has the same sha256 on three trees: the stack, R0563's `d55e59aa` and R0564's `fb4e35bb`.

## 4. verify on a clean clone (`evidence/verify_summary.txt`)

`git clone --no-hardlinks` of the stack at **`19ac5311`**, detached, clean, the local Reference tags present; `cmake -DCMAKE_BUILD_TYPE=Release`; `flock -x /home/francesco/aminds-build/.timing.lock nice -n 19 cmake --build build-verify -j3 --target verify`; nothing of mine ran beside it.
- **VERIFY_EXIT=0 at the first attempt**, 21:14-22:16. **33,827 `[PASS]` lines**, 49,423 lines, **0 lines beginning `[FAIL]`**. Log sha256 `0a73d97e…` (not committed).
- **The count is exactly additive:** 33,548 (the R0559/R0562 A freeze's verify) + 259 (R0563's 33,807) + 20 (R0564's 33,568) = 33,827.
- **No host-load flake fired**, so no A/B was needed. Read from the log: R0536 T10 PASS (18 variants chk=0 to=0); R0542 `test_bf_e2e` 14 checks, 0 failures; R0541 T-WAKE-LAT `real` p50 83 ns, p90 125 ns (threshold 550 ns).
- Read from the log: the Reference "plus 7 correction(s)"; R0563's test 101 checks 0 failures **in each tree**; T-DIFF byte-identical on T1, T2, T3, T6, T8, T13 and RND1-3; T-TEXT; **T-REFGUARD PASS**; R0564's T-PKT 1,289, T-OLD 30, T-FW 13, T-BRIDGE 14, T-FILTER 175, T-MENU 99, T-CAT 277, T-SWAP 69 (F form) and 8 (hash form), T-PANEL 4,729 / 5,397 / 5,397, T-HASH PASS twice, T-FONT PASS; CS7 PASS with both releases' hunks; B12 19 rules, 0 failed; `check_cores_default` every rule holds; **R0543's runner 76 of 76 killed** (with both declared directories, conflict 2); the R0559 loop-split check LS0-LS4 PASS on the stack's own F and S1 images.

## 5. R0563 on the stack

- **Tests in both trees:** section 4 (101 and 101).
- **Mutants** (`mutate_ipl_write_latency.sh` on the clean clone; `evidence/mutants_stack.txt`): **R0563 MUTANTS: PASS**. M0 passes in both trees; all 14 mutants are killed in both trees, each by the same tests as in R0563's record (M11 by T5).
- **The goldens are R0563's, unchanged:** `git diff origin/r0563-gate3 19ac5311 -- golden reference src/machine` is empty; the 70 F lines and the END totals `afad6b6db3edfa06`, `c2ef45e269d68d29`, `6bbc51705a9f06ba` are R0563's. The Oracle's (G) arm regenerates the three titles with the corrected Reference and finds them equal to `golden/` line by line, END equal (section 7).
- **Eon's host check** (`eon_script_check.sh`; `evidence/eon_host_check_stack.txt`): **R0563 EON: PASS**. Both trees print the same; the wolf part switches at field 4913 with late 0; its 25 lines equal R0563's own evidence byte for byte.

## 6. R0564 on the stack

- **The T-* tests:** section 4.
- **Mutants** (`evidence/mutants_stack.txt`): T-FILTER **8 of 8 killed**; the observation check **20 of 20 killed**, every control as required.
- **T-ID** and **C-3:** section 9.
- **The firmware:** section 10.

## 7. The host Oracle at epsilon = 0

**Serial, R0563's `oracle_r0563.sh`** (the verify build; `evidence/oracle_serial_stack.txt`): **R0563 ORACLE: PASS** on State of the Art (12,800 fields), Capricorn One (12,000), Workbench 1.3 (6,000), Spooky Town (18,500) and Eon disk A (5,700). Each title: `oracle frames` and `oracle audio` VERDICT PASS against the corrected Reference, 0 rows and 0 samples differing, the F lines equal; for the three acceptance titles, the corrected Reference also equals `golden/`, END included. **Every verdict line equals R0563's own `oracle_serial.txt`.** Spooky Town's END is `3b92cdef…`, Eon's `51e1dc48…`.

**The cores schedule, R0555's `oracle_r0555.sh`:** one title at a time on the verify build (`evidence/oracle_cores_r0555_*_stack.txt`, `evidence/oracle_cores_compare.txt`): **"ORACLE R0555: epsilon = 0 ... every check holds" on all four titles**, Workbench 1.3 31 PASS, Capricorn One, State of the Art and Spooky Town 26 PASS each, 0 FAIL. Each exits 5 because of the host-only `rcm` FINDING, R0563's (and R0557's) same reading. The counts equal R0563's own files. Once the two host-scheduling peaks (`row_peak`, `smp_peak`) are masked, the `[PASS]` lines are R0563's word for word on Workbench 1.3 and State of the Art. On Capricorn One (6 lines) and Spooky Town (4) only the cores runs' lengths past the serial run's differ: how far the cores schedule ran before it stopped, a host-timing quantity. The serial lengths every check compares on are equal.

## 8. With the menu never opened, the stack equals R0563 alone

R0564 is board code; the host has no menu, so every host run is the "menu never opened" case.
- **The trees:** `golden/`, `reference/` and `src/machine/` are identical to R0563's. The stack differs from R0563 only in R0564's files: `src/hal/rpi4/`, `src/hal/am_input_bridge.c`, `src/hal/am_input_port.c` and the three input headers.
- **The outputs** (R0562's `oracle_r0562a.sh`, candidate = the stack's verify build, "unchanged" = R0563 alone, built from a clean clone of `d55e59aa`; `evidence/oracle_identity_stack_vs_r0563.txt`): **R0562 A oracle: PASS, 54 PASS, 0 FAIL** on State of the Art, Capricorn One, Workbench 1.3 and Spooky Town. For each title, the stack's serial manifest, rows, raw audio and barrier stream with groups (the whole-machine hash at every line) are **byte-identical to R0563's** (`cmp`), and `oracle barriers` reads identical: 3,993,600, 3,744,735, 1,872,000 and 5,772,000 barriers. The F, S and END lines equal `golden/` (R0563's), and Spooky Town's END is `3b92cdef…`. Frames and audio pass against the corrected Reference. The cores run (seed 1) has the serial run's files as byte-equal prefixes, with ww = 0 and mw = 0.
- **Eon disk A** (`tests/host/stack_eon_identity.sh`, new, because `oracle_r0562a.sh` does not carry Eon; `evidence/eon_identity_stack_vs_r0563.txt`): **STACK EON IDENTITY: PASS.** Manifest (295,794 bytes), rows (14,261,408), audio (25,231,048) and barriers with groups (156,499,232) are byte-identical to R0563's. `oracle barriers` reads identical at 1,778,400 barriers. 5,700 F lines; END `51e1dc48…`, the corrected Reference's (section 7).

## 9. T-ID and C-3 on the stack

**T-ID** (ADR-0086 A1.7, the identity form; `evidence/tid_identity_stack.txt`). The base was rebuilt by the shipped recipe at `a2b1e900`: **byte-identical to `kernel8-r0559-shipped.img`** (`a0c8f9dc…`).
- **R0564's final form:** the shipped recipe at the stack's `19ac5311` (kernel8 `bab07f62…`): **T-ID (identity): PASS**. One symbol each, both at `0x809d0`; entry mod 64 equal (16); 128 instructions, 4 raw words differ, all data-address words resolving to `g_xrgb_lut+0x0`; no branch from another function to the entry; the source text equals `a2b1e900`'s.
- **The sitting's five F images** (Eon, Spooky Town, State of the Art, Capricorn One, Workbench 1.3): **T-ID (identity): PASS on each**, the same readings.
- **The identity form's selftest** on the base: passes on itself, every mutant fails.
- **ADR-0086 A1's stop rule did not fire.**

**C-3, the whole-image comparison** (evidence, not a gate; R0564's `image_compare.py`):
- (a) **the A1 base against the shipped recipe at `19ac5311`** (`evidence/c3_a_base_vs_stack.txt`): 1,344 functions in common, 40 differ, 9 only in the stack. R0564 alone had 34 and 8; the stack adds R0563's machine changes (`ipl_note_write` the ninth function only in the stack; `am_chipset_custom_write` 752 -> 808 instructions).
- (b) **R0563's F Spooky Town image against the stack's** (what R0564 adds on R0563; `evidence/c3_b_r0563_vs_stack.txt`): 1,345 in common, 36 differ, 8 only in the stack (the menu's and the panel's functions, `sink_host`, and two now out of line: `ks_disk_swap`, `sd_init_sequence`). Besides the HAL functions R0564 edits, **unedited 68000 handlers' inlining changed** (`handle_adda_*_di`, `handle_suba_*_di`, `handle_clr_w_ix`, `handle_dbhi` 184 -> 64 instructions, `handle_sub_w_pcix_dn`). `fb_on_line` is unchanged at `0x809d0`. **The drain moved:** `am_bus_present`'s entry from mod 64 = 48 to 0, `am_bus_deliver_rows`'s from 0 to 16.
- (c) **R0564's F Spooky Town image against the stack's** (what R0563 adds on R0564; `evidence/c3_c_r0564_vs_stack.txt`): 1,352 in common, 16 differ, 1 only in the stack (`ipl_note_write`): R0563's machine functions and the same handlers.
- **As A1 says, T-ID guards `fb_on_line` only; boot 2's rule L is the guard for the rest**, and on the stack it guards both releases' code-layout effects at once (the run sheet says what a failure means).

## 10. The sitting's images (`tests/target/build_stack_r0563_r0564_images.sh`, `.out`, `stack_r0563_r0564_images.txt`, `stack_r0563_r0564_SHA256SUMS.txt`)

From a clean clone of **`19ac5311`**: **STACK R0563+R0564 IMAGES: ALL CHECKS PASS**. Each image's configure lines, name, disk and ` disk-menu=on` are checked, and `tools/check_rpi4_boot_image.sh` passes (41 PASS each). In `/home/francesco/aminds-build/stack-r0563-r0564-images/` with `SHA256SUMS` (`sha256sum -c`: all OK); the build directories are in `stack-r0563-r0564-images.build/`, **`build-stack-cmp` included** (`refexport_new --version` = `19ac5311…`, kept for the H rows' `board_compare` after the sitting).

| boot | file | kind | banner name | disk | sha256 |
|---|---|---|---|---|---|
| 0 | `aminds_kbd-r0564.uf2` | the RP2040 firmware | - | - | `d9753901b13fede4865413d4d14fc3426947167b326f2834d4f245cf0adf1e89` |
| 0 | `kernel8-r0559-shipped.img` (not built here) | the shipped image | r0559-shipped | Wb13_1.adf | `a0c8f9dcfecd45efef2f8897e772a7d813248c640c07b82bf42b71e52cb23907` |
| 1 | `kernel8-stack-c1-f-eon.img` | F | stack6364-f | Eon (The Black Lotus) A.adf | `a85a97d76292faa01ce6e27629d868b263752c2d350d0520dc69a4e1df248d96` |
| 2 | `kernel8-stack-c2-f-spooky.img` | F | stack6364-f | spooky_town_fixed.adf | `8b67cbf7dc6011acbf6131aab142cb8b58c520604dc06adcb3b796607f19ba4b` |
| 3 | `kernel8-stack-c3-p-spooky.img` | P (core-0 probe) | stack6364-p | spooky_town_fixed.adf | `0b1dbea37434a5922dbac48a5add6ab67cf193636245bc74ee8aea62912b2ea8` |
| 4 | `kernel8-stack-c4-h-wb13.img` | H | stack6364-h | Wb13_1.adf | `6f66a122d456faa989e553847b8c10486acd13e1f3da3738df604880072d37bd` |
| 5 | `kernel8-stack-c5-f-sota.img` | F | stack6364-f | State of the Art (Spaceballs).adf | `9d5d5ce8613c417e4c2abacdf5a7175387dd649b84d47cff3c2f00f7e59cdf08` |
| 6 | `kernel8-stack-c6-f-capricorn.img` | F | stack6364-f | Capricorn One (Cydonia).adf | `4d4b3bcb81b5cbaca975fc50441fe87bf172ea0ec7c884c63bf7fa7ee83e0ac6` |
| 7 | `kernel8-stack-c7-f-wb13.img` | F | stack6364-f | Wb13_1.adf | `1825847f9296e7cdfe916d427de965de8f7b93c2c635eeea17ea389d880bf3ad` |
| 8 | `kernel8-stack-c8-h-sota.img` | H | stack6364-h | State of the Art (Spaceballs).adf | `b21f746e7bde75694a473a287aab4510741043743cd7c9937a0785ca14cc4f04` |
| 9 | `kernel8-stack-c9-h-capricorn.img` | H | stack6364-h | Capricorn One (Cydonia).adf | `b94dede68573889032bda1016fb8cab77c1acb66ff12da2a96f9bfbb1616025e` |

- The H images' banner carries `board-hash=on id=19ac53116cc0d6dbfc33d03cbad445e12ec26ab9`.
- **The firmware is byte-identical to R0564's `aminds_kbd-r0564.uf2` (`d9753901…`)**, as expected: neither R0563 nor the stack touches `firmware/`. The recipe makes a difference a FAIL. Boot 0 is therefore R0564's boot 0, unchanged.
- Each kernel is named for its boot (`kernel8-stack-c<N>-<kind>-<title>.img`, log `stack_c<N>_<kind>_<title>.log`). Boot 0 runs `kernel8-r0559-shipped.img` with log `stack_c0_fw_r0559.log`.

## 11. The run sheet (`run_sheet.md`, Italian)

It opens with the table kernel | nome log | esito da verificare, one row per boot, **10 boots** (0-9; R0563's 8 and R0564's 5 merged: Eon, Spooky Town F and Workbench 1.3 H each appear once and carry both releases' checks). Then, merged without repetition: the picotool steps, the keyboard-Shell steps, the stop rules, how each row is read, his answers per row.
- **The skip rule removes no row.** The comparison is against what last passed on the board (R0559 shipped); the stack equals R0563 alone on the PC, and R0563 alone changes every title (Eon by design; Spooky Town 322 F lines; State of the Art field 4008; Capricorn One field 219; Workbench 1.3 68 fields of audio).
- **A proposal, left to him:** boot 7 (F Workbench 1.3) may be redundant beside boot 4 (H Workbench 1.3: the same title, every field compared with the PC). Against it: boot 7's image is the one that would ship, and boot 4 runs without the flip core. The sheet asks "avvio 7: salta / tieni"; I did not remove it.
- **Rule L on the stack:** a failure at boot 2 cannot be attributed to one release. The sheet proposes the two single-release Spooky Town images already built (`kernel8-r0563-f-spooky.img`, `kernel8-r0564-f-spooky.img`) as his decision.

## 12. Deviations and my own errors (recorded, not smoothed)

1. **`__pycache__` written into four trees.** I loaded `tests/r0542_frozen_view.py` with Python to cross-check the pre-R0542 view; that wrote `tests/__pycache__/` into the stack worktree, R0563's and R0564's Gate 3 worktrees and the clean clone (after its verify had finished). I removed all four; `git status` of the two release worktrees is clean.
2. **A weak first comparison of Eon's check:** I first compared my run with R0563's evidence by grepping both and cutting R0563's to my line count, which could match a prefix by accident. Replaced, before committing, by an exact `diff` of the 25 lines against R0563's lines 2-26.
3. **A missing blank line** in my first resolution of the frozen view (before `def pre_r0542`); fixed before the merge commit.
4. **The two releases are not integrated serially** (`CONCURRENT_RELEASE_PROTOCOL.md` rule 4: merge one, freeze it, then the next). That is his decision for this sitting ("a: pila unica"), as with R0559 and R0562 A. Nothing is merged to `main`, and neither release is frozen.
5. **The images' commit precedes the evidence commits.** `19ac5311` is the code and the recipe; later commits add documents and one host test script (`stack_eon_identity.sh`), as R0563 and R0564 each did.
6. **R0536's runner** (section 2.3): fixed for R0564's half; the older half is left as found.
7. **Temporary directories left in `TMPDIR` by checks, found while cleaning up my scratch, and removed (mine only, by literal path):** 25 `cd1r0564.*` (76 KB each), all made after 21:00 by my runs (verify, R0543's runner, my direct run of `check_cores_default.sh`). The cause is **R0564's CD1 layer** in `tests/check_cores_default.sh`: `tempfile.mkdtemp(prefix="cd1r0564.")` is never removed. Also three `r0536_mut.*` (R0536's runner keeps its scratch when the unmutated copy fails) and one `r0543_pc.*` and one `r0543_st.*` from my verify. Older `r0543_*` directories from earlier sessions were left alone. Not fixed here; for the main session.

## 13. For Francesco (and the main session)

1. **The sitting:** `run_sheet.md`, 10 boots, with the question on boot 7.
2. **The images are built, not placed**, in `/home/francesco/aminds-build/stack-r0563-r0564-images/`.
3. **R0563's open items still stand**, the stack changes none of them: C-10 (Workbench 1.3's host cost, median +1.7 to +1.8 %); R-DNHIST-REF, R-A36-REFCOMMENTS and R-REF-IMG-SIZE for the freeze's sweep; the local tag.
4. **R0564's open items still stand:** R-DM-FWHASH (the saved flash at boot 0), R-DM-COST (boot 3), the font (boot 3), R0562's P3c/P3d pre-merge rules, the log grammars against the first capture with the new tokens.
5. **New:** R0536's runner (section 2.3); CD1's leaked temporary directory (section 12 item 7). And at a freeze, **R0564's declared patches must be re-cut again** if the merge onto `main` moves `main.c` or the board CMakeLists.
6. Gate 4 owes the board; Gate 5 the freeze of each release (or of the stack, his decision).
