# R0564 Gate 3 record

- **Model:** Opus 5.5 (`claude-opus-5-5`), the `gate-new-mechanism-implementation` subagent (rule 13, decided once at Gate 0). Configured effort: high (`~/.claude/settings.json`, `modelSettings."claude-opus-5-5".effortLevel`; the project's `.claude/settings.json` carries no model key). The effort actually served is not observable from this session.
- **Branch / worktree:** `r0564-gate3` in `/home/francesco/aminds-build/r0564-gate3-wt`, from `main` at `debbe2be`.
- **Merged in:**
  - `r0564-font` at `ea34ec81`, then `357310e6` (the comparison), then `6dd61844` (45 glyphs redrawn by his "A");
  - `r0564-observe` at `bca12b14` (the host observation).
- **Authority, in order:** Manifest v2.2 -> `R0564_Disk_Menu.md` -> ADR-0086 and its **Amendment A1** (RATIFIED 2026-11-18, his "a: ratifico (Recommended)" and "a: sì, anche aperto (Recommended)") -> **spec revision 3** (`specs/disk_menu_rev3.md`) -> tests -> code.
- **Two parts.** Part 1 (2026-11-17) stopped at T-ID; the release went back to Gate 1 and came back with A1. Part 2 (2026-11-18) resumed on spec revision 3 and did everything that remained.

## Part 1 (2026-11-17): stopped at T-ID

**What happened.** T-ID failed on the ratified form (ADR-0086 D4.1: one per-line test in `fb_on_line`, a `noinline` tail call into the two panel variants).
- **The failure.** Both existing store loops kept their instructions, but with a different register allocation, and the loop heads moved (doubled loop mod 16: 0 -> 8; woven: 8 -> 0).
- **The base counted.** The shipped recipe at `a2b1e900` rebuilds `kernel8-r0559-shipped.img` byte for byte (`a0c8f9dc…`).
- **The evidence:** `tid/tid_verdict_c04efd0b.txt`, and the experiment `tid/tid_verdict_experiment_b.txt`.
- **The options.** `tid/options.txt` compares S, F and R.
- **What followed.**
  1. He chose S.
  2. A1 was drafted, reviewed blind (`docs/gate2_a1_review.md`: PASS WITH CONDITIONS C-1..C-10), revised to revision 2, and ratified.
  3. The identity form of T-ID was built: `tests/host/tid_identity.py`, selftest with 9 mutants.
  4. The whole-image comparison was made (C-3).

**Part 1's tests**, all still standing:

| test | result |
|---|---|
| `test_input_bridge` | 26 PASS |
| `test_rp2040_firmware` | 91 PASS |
| `test_am_hid_report` | 29 PASS |
| `test_am_keymap` | passes |
| `test_disk_select` | 16 PASS |

**Test-authoring bugs fixed in Part 1:** `tid_compare.py`'s loop detection, and its selftest's tail-call clause.

## Part 2 (2026-11-18): Gate 3 on spec revision 3

### 2.1 What was built (commits on `r0564-gate3`)

| commit | content |
|---|---|
| `85b75985` | **spec revision 3** (`specs/disk_menu_rev3.md`; its byte-identical `.txt` twin was moved onto it by `git mv` at the freeze): revision 2 with the reviewed delta folded in by `specs/fold_rev3.py`, plus section 14, which resolves the ten places Part 1 found where revision 2 was silent |
| `5ced53e0` | **the sink switch (A1, S3 form)**. `fb_on_line` is restored to the shipped text. `fb_on_line_panel` (and `_c0p` in probe images) reaches the base only through `panel_base`. The switch is in the latch. `am_fb_rpi4_panel_attach` takes the sink and sets the four `[wiring]` pointers. `am_fb_panel_mark` is new. The CMake help text is updated. **T-ID's identity form was run immediately: PASS.** |
| `71dd0960` | the §10.3 structure checks amended where they live, R0529's extractor, harnesses and mutants, and T-OLD, T-PKT, T-BRIDGE, T-FW, T-FILTER (with its mutants), T-MENU, T-CAT |
| `45090bfa` | T-PANEL, T-HASH, T-SWAP (F and hash forms), T-FONT; the menu unit's observation row (18) and R16 (g) (iii) with their 20 mutants; the tests registered in ctest and in `verify`. **Two real defects found by T-PANEL and fixed here** (2.4) |
| `4091e25f` | the packet contract's own text (§2 TYPE and ARG rows, §3 HOST, §4 an unknown type, §5 a host key, §6 the codec copy; spec 3.1); `ks_cut`'s dated correction extended with A1's `on_line` store |
| `5833160e` | `tests/target/build_r0564_images.sh`. **The images and the firmware are built from this commit** |
| `b3f0d31d`, `fca684b8` | the image record, the final T-ID and C-3 evidence, the run sheet; the Oracle tools' equivalence |
| `3b590973` | the frozen-identity checks verify found, amended where they live (2.7); test and check files only |
| `907607d1` | four more checks and one verify bug of R0564's own, found past R0536 (2.7); the root CMakeLists' echo text, test and check files only |
| the last commit | the full host Oracle's verdict (`oracle_r0564.txt`), the verify result, this record |

### 2.2 Tests: every new test of spec 10.2, and its result

| test | file(s) | result |
|---|---|---|
| **T-PKT** | `test_dm_packet.c` | 1,289 checks PASS: the codec with HOST; every ARG; the 256 ARGs are 1 accepted, 255 reserved |
| **T-OLD** | `test_dm_old.c`, `ref/` | 30 checks PASS. **The pinned base bridge is hashed at start-up:** the three copies' sha256 are the ADR's. MENU `0x10` and `0x11`/`0x7F`/`0x80`/`0xFF` give 0 phantoms and 0 losses over 589,824 runs each. Each of `0x01..0x0F` gives a phantom. D1.2's rule is checked for MENU. 3.5 s |
| **T-FW** | `test_dm_firmware.c` | 13 checks PASS: one HOST on the press, none on the release or a repeat, the first report after init, the rollover, `host == NULL`, end to end through the packetizer and the Pi's bridge |
| **T-BRIDGE** | `test_dm_bridge.c` (and `tests/machine/test_input_bridge.c` on the new signature, 26 PASS) | 14 checks PASS |
| **T-FILTER** | `test_dm_filter.c`, `mutate_dm_filter.sh` | 175 checks PASS: P1 200/200 seeds identical; P2, P2' (RESET, detach/attach), P3 (SEQ gaps), P4: 0 violations over 1,000 seeds x 20,000 steps each; the C5 deterministic cases. **Mutants: 8 of 8 killed.** M7 first survived; see 2.4 |
| **T-MENU** | `test_dm_menu.c` | 99 checks PASS: the state machine, paging at 256 (26 pages), the request once, each D7.2 row, inserting, C-5 (a), C-1, N-8, the row texts, the cut of a 63-character name |
| **T-CAT** | `test_dm_catalogue.c` | 277 checks PASS: the bound 256, REFUSE_FULL/LONG, the sort (case-insensitive, total, stable, CP437 unsigned), the gesture cycling the sorted order |
| **T-SWAP** | `test_dm_swap.c`, `extract_menu_driver.sh` | **F form 69 checks PASS; hash form 8 checks PASS.** The board's own text is extracted from `main.c` (15 functions plus `ks_field`'s request block) over the real machine and disk units with R0529's fake card. Every D7.2 outcome is forced; the boot's order and the drive word are covered (C-8); FOREIGN in four ways; SAME at first sight and at the take; the 6-field bound counted late; C-5 (b); the gesture's overtake (REFUSED_PENDING); the restore for the gesture; the hash form compiled with no `g_swap` (C-4) |
| **T-PANEL** | `test_dm_panel.c`, `run_panel_tests.sh` | **PASS in all three builds** (std 4,729 checks; flip 5,397; flip2560 5,397). The closed scenarios' row hashes equal the PINNED BASE DRIVER's (32 / 64 / 64 scenarios). Open: equal outside `[px0, px1)` x rows 128..383, the panel inside; short lines; both parities and widths; the buffer the bytes land in; `fc_rows_after_marker` +1 a draw (C-8); the switch only at a latch; no `fits`, no switch; stale masks for *k* = 1, 2, up to 8 (400 trials); the latched buffer never changes between latches; `row_published`, both rules; the palette |
| **T-HASH** | `test_dm_hash.c`, `run_hash_dm.sh` | PASS in two builds: the 313-row `bh_frame_row` stream identical, menu open and closed |
| **T-FONT** | `check_menu_font.sh` | PASS: `gen_menu_font.py --check`; the comparison's output (distances, shifts, RESULT: PASS, no bitmap rows); re-run here at distance 2: PASS |
| **T-ID** | `check_fb_on_line_identity.sh --identity`, `tid_identity.py` | **PASS** (2.5) |

ctest `r0564_*`: 12 of 12 PASS. The two mutant runners are registered `DISABLED` and run by name: filter mutants 8/8 killed, observation mutants 20/20 killed.

### 2.3 The structure checks (spec 10.3)

| check | action | result |
|---|---|---|
| `tests/check_input_boundary.sh` (2) | amended: each sink calls its filter and its push; `sink_host` only the host entry | PASS |
| `tests/check_pointing_integration.sh` (4) | unchanged (the prefix still matches) | PASS |
| `tests/check_component_observation.sh` | amended:<br>- `%GROUP_PORT` (2 functions), `%GROUP_DRV` (`sink_host`, `kbd_input_disk_menu`), R3 (`g_disk_menu`);<br>- row (13) gains (p) `ks_menu_step`'s place, (q) `g_df0_drive`'s writers, (r) the boot's order;<br>- **new row (18)**, the menu unit (R1, R3, R4a, R4b, R6, R7);<br>- **new R16 (g) (iii)**, the Kickstart sink's writers (A1 Amends 23c);<br>- the runner requires 18 rows | PASS, 21 rows; **20/20 mutants killed** (`mutate_dm_observation.sh`) |
| R0529 `mutate_swap_observation.sh` | anchors amended (S13, S14, S20, S22, S25, S29) | 29/29 killed |
| R0529 `extract_swap_driver.sh`, its three harnesses, `mutate_swap_driver.sh` | the return type, `g_df0_drive`'s line, `am_disk_outcome.h`; V4, V5, V7, V9 | `swap_seq`, `swap_diff` PASS; T-V 12/12 killed |
| `tests/check_audio_lazy_structure.sh` (d) | 4 new rows (57) | PASS |
| `tests/check_board_hash.sh` (7), (12) | (7) pattern amended; (12) unchanged | PASS |
| `tools/check_rpi4_boot_image.sh` | :448 amended (Part 1); run on every image | 41 PASS each |
| `tests/check_display_window_spelling.sh`, `check_input_integration.sh`, the log grammars | re-run | PASS; **no capture with the new status tokens exists yet** (the first is boot 1's) |

### 2.4 Defects and test-authoring bugs found (recorded, not silently corrected)

- **Real defects in the code, found by T-PANEL (fixed in `45090bfa`):**
  1. `am_fb_rpi4.c`'s `#include "am_menu_font.h"` sat inside `#ifdef AM_CORES_FLIP`. An image without the flip core (the board-hash image among them) would not have compiled.
  2. `fb_flip_started` was unused in such images, and `-Werror` refuses that.
- **A missing test case, found by a surviving mutant.** T-FILTER's M7 (a MAKE while closed not clearing `owned`) first survived: the random sessions never fill the queue, and the rule matters only after a refused BREAK before an open. A C5 case was added (a BREAK refused, the open, a fresh press after the close); M7 is then killed.
- **A defect in R0564's verify registration (found by run 3, fixed in `907607d1`):** the echo line's parentheses broke `/bin/sh`.
- **Test-authoring bugs:**
  - T-MENU: the position "13/256" right-aligned to cell 78 starts at cell 73, not 72.
  - T-PANEL: the first render after an open redraws the whole other buffer (ADR-0086 D4.6), so the *k·c + c* bound does not apply to it.
  - T-SWAP: the fake card holds files A-D only, so two FOREIGN cases used names it could not load.
  - The extractor: `for pat in ${pats}` word-split each pattern.
  - Row (18): `my @want = (A), (B);` assigned A only.

### 2.5 T-ID (identity form, A1.7): PASS

- **The base:** the shipped recipe at `a2b1e900`, byte-identical to `kernel8-r0559-shipped.img` (`a0c8f9dc…`).
- **The ON image:** the same recipe at `5833160e` (kernel8 `5416a3b1e08715747401e12bfbae158baac606cd443e09d5831e8073ae60f25d`).
- **Result** (`tid/identity_verdict_final_5833160e.txt`):
  - one symbol each, both at `0x809d0`;
  - entry mod 64 equal;
  - 128 instructions, 4 raw words differ, all data-address words, both pairs resolving to `g_xrgb_lut+0x0` in both builds;
  - no branch from any other function to the entry;
  - source text equal to `a2b1e900`'s.
- The sitting's two F images also pass (`tid/identity_verdict_sitting_f-{spooky,eon}.txt`).
- **The selftest:** the base passes against itself, and all 9 mutants fail.

### 2.6 C-3, the whole-image comparison (evidence, not a gate)

`tid/image_compare_final_5833160e.txt`: base against the final F image, 34 of 1,344 functions differ.
- **Unedited functions whose inlining changed:** five 68000 handlers (`handle_adda_w_di`, `handle_adda_l_di`, `handle_suba_w_di`, `handle_suba_l_di`, `handle_eori_w_pd`, each one more call), and `am_sd_rpi4_init` (1,040 -> 60 instructions).
- **The drain moved:** `am_bus_present`'s entry from mod 64 = 0 to 32, `am_bus_deliver_rows`'s from 16 to 48.
- **`fb_on_line`:** unchanged at `0x809d0`.
- As A1 says, T-ID guards `fb_on_line` only. **Boot 2's rule L is the guard for the rest.**

### 2.7 The host verify and the Oracle

**The host Oracle at ε = 0: PASS** (`docs/gate3/oracle_r0564.txt`).
- **What ran.** R0562's `oracle_r0562a.sh` on the three acceptance titles, cores seed 1:
  - the candidate built at `5833160e` (the sitting's commit);
  - the unchanged machine built at `debbe2be` (main);
  - the ROM and the diskettes read in place.
- **State of the Art, Capricorn One, Workbench 1.3**, each:
  - (1) manifest, rows, raw audio and the barrier stream with groups are byte-identical to the unchanged machine's, and `oracle barriers` reads identical;
  - (2) the F, S and END lines equal the golden's;
  - (3) `oracle frames` and `oracle audio` against the Frozen Reference: every field exact, 0 rows and 0 samples differing, VERDICT PASS;
  - (4) the cores run: the serial run's files are byte-equal prefixes of it, the F lines are equal, and ww = 0, mw = 0.
- **Why it ran late.** The first attempt (2026-11-18, 08:3x) died when the shared disk filled (ENOSPC). Its output was truncated and invalid, and is not used. Commit `fca684b8` therefore recorded an equivalence instead (`oracle_equivalence.txt`): the candidate's tools equal main's byte for byte except for the commit id and the ELF build-id note. The coordinator then freed the disk (12 GB free), and the full run above was made on the same two builds. **It replaces the "impossible" note**; the equivalence file stays as the record of that step.

**The host verify.**
- **Run 1** (clean clone at `4091e25f`) died with ENOSPC. Not used.
- **Run 2** (the same clone and commit, `r0564-g3-verify2.log`) stopped with VERIFY_EXIT=2 at `tests/check_smp_barrier.sh`, after 31,884 PASS lines. B11 and B12 failed:
  - B11: R0539's hunks of `main.c` and the board CMakeLists no longer reverse-applied, because R0564's edits are not under an `AM_CORES` conditional;
  - B12: the observation check is no longer R0541's pinned text, and the three `include/aminds` headers differ from the base.
  - Verify stops at the first failing command, so nothing after B11/B12 had run. **Running the remaining frozen-identity checks by hand found three more failures**, none in spec 10.3's list:
    - `check_cores_default.sh` CD1: R0562's declared patch no longer reverse-applies, because R0564's CMake hunk is next to it;
    - CD7: `AMINDS_DISK_MENU` was unclassified;
    - R0541's `off_preprocessed_identity.sh` (CS7): the three headers.
- **The fix, `3b590973`.** Each check is amended where it lives, in the way R0550, R0559 and R0562 did, with dated history notes:
  - **a ninth layer** in `tests/r0542_frozen_view.py` (`R0564_DECLARED`):
    - `releases/R0564_Disk_Menu/tests/host/declared/src__hal__rpi4__{main.c,CMakeLists.txt}.patch`, each the whole of R0564's edit cut against `debbe2be`;
    - taken off first, with zero fuzz;
    - reverse-applied, each gives main's bytes exactly;
  - **B12:** the observation check's pin moved (the previous value is kept), and the three headers pinned in `R0549_PINS`;
  - **CD1:** R0564's layer taken off first. **CD7:** `AMINDS_DISK_MENU` exempt, with its reason;
  - **CS7:** R0564's declared header hunks applied last;
  - **R0543's runner** copies the new declared directory.
  - **R0562's `check_r0562_instrument.sh` P7** (not in verify or ctest): the draw slot has two end sites, the second being A1.4's `fb_on_line_panel_c0p`.
    - Its P3c and P3d are pre-merge rules (base = `git merge-base HEAD main`). They fail on any tree whose head is its own base, as `main` is: shown with `R0562_BASE` set to HEAD.
    - Its selftest kills 10 of 10 mutants.
- **Re-checked at `3b590973`:**
  - `check_smp_barrier.sh`: 19 of 19 rules;
  - CS7;
  - `check_cores_default.sh`: every rule holds;
  - `check_smp_flip.sh`: 10 of 10;
  - `check_smp_release.sh`: 30 of 30;
  - R0558's S1-S7;
  - R0543's runner: 76 of 76 mutants killed.
- **None of this changes code:** the images built from `5833160e` stand.
- **Run 3** (clean clone at `3b590973`, `r0564-g3-verify3.log`) passed B11 and B12. It then stopped at R0536's `run_unit_tests.sh`: **T10 FAIL**, a live barrier test over pinned threads, at host load 6-7 (another agent shares the host).
  - **This is not R0564's.** R0564 does not touch `smp_bar*`. Two interleaved rounds fail the same way **on the unchanged tree `debbe2be`** (T10 both times, T11 in round 2 on both): `verify_r0536_t10_ab.txt`. R0559 and R0562 recorded the same flake.
  - So, following R0562's method, **the 213 remaining commands of the recipe** (`build.make` from line 877) were run in order, each failure recorded and the run continued (`verify_resume_3b590973.sh.txt`). **207 passed, 6 failed:**
    1. **Command 110, R0564's own verify echo: a defect of `45090bfa`.** "T-SWAP (F and hash)" holds parentheses that `/bin/sh` refuses ("Syntax error: "(" unexpected"), so `verify` itself would have stopped there. The R0564 tests after it all passed. Re-worded.
    2. **R0461's `check_display_window_spelling.sh` (1b)** counted the byte-pinned base header `tests/host/ref/am_fb_rpi4_base.h` as a second definition of the presented rectangle. It is now left out by name, and only while its sha256 is the pin. *(Correction: 2.3 above said this check PASSED. That was before `ref/` existed; it failed from `45090bfa`.)*
    3. **R0488's `check_interlace_gating.sh`:** `fb->lace` 5 sites and `fb->field_parity` 4, against 3 each, because `fb_on_line_panel` reads the base's field state. The three-site counts are now taken outside it, and inside it exactly 2 and 1 reads with no store. Three scratch mutants (a store, a parity dropped, an extra read in the base) are killed.
    4. **R0546's `mutate_interlace_gating_r0546.sh`:** its set_field mutant's anchor did not include the latch `ks_cut` now holds. Amended; 4 of 4 killed.
    5. **R0550's `mutate_presented_area.sh` MA16:** its anchor now occurs twice, because the panel repeats the vertical test. It now carries `fb_on_line`'s own return; M0 passes and MA16 is killed.
    6. **R0542's `test_cores_bf_e2e`**, the cores schedule: "3098 lines equal, 1 not compared", at load 6-7 (R0558's recorded flake). At load 1-3, interleaved, **candidate 3 of 3 and unchanged tree 3 of 3, 14 of 14 checks each** (`verify_bf_e2e_ab.txt`).
  - Items 1-5 are fixed in `907607d1`: the root CMakeLists' echo text plus test and check files, no source code.
- **Run 4** (the same clone at **`907607d1`**, `r0564-g3-verify4.log`), with the host quieter: **VERIFY_EXIT=0**, the whole recipe end to end, 33,568 PASS lines, no failing rule. **Everything that passes on `main` passes here.**

### 2.8 The images and the firmware (built, not placed)

All five files come from `5833160e` by `build_r0564_images.sh`, a clean clone. They are in **`/home/francesco/aminds-build/r0564-images/`** with `SHA256SUMS`; the build directories are in `r0564-images.build/`. Nothing was placed in the delivery directory.

| file | sha256 | checks |
|---|---|---|
| `kernel8-r0564-h.img` | `99dbd443df97e5c21c9a9aae8cfc981298b1b6c3fd4bde063b27031fc8612f2e` | the board-hash image with the cores and the menu, Wb13_1.adf; `board-hash=on id=5833160e…`; 41 PASS |
| `kernel8-r0564-f-spooky.img` | `357b3311471501661c41db39196e9075aea743d022f5c5d641c820b7c59b46f9` | F, spooky_town_fixed.adf; 41 PASS; T-ID PASS |
| `kernel8-r0564-f-eon.img` | `80f5d5a080b930fb32820d21c9f1c423f1f46473dbb7b2f8792fffaa74816024` | F, Eon (The Black Lotus) A.adf; 41 PASS; T-ID PASS |
| `kernel8-r0564-p.img` | `20156edc27773e000678fabd99100b9ab4316679766d648dc7df7b95d7752f88` | P (`core0-probe=on disk-menu=on`), spooky_town_fixed.adf; 41 PASS |
| `aminds_kbd-r0564.uf2` | `d9753901b13fede4865413d4d14fc3426947167b326f2834d4f245cf0adf1e89` | the RP2040 firmware, 66,560 B, 0 warnings; the same bytes as a second, independent build of the same sources |

- Every image's banner carries ` disk-menu=on`.
- `refexport_new` at the same id is built (`r0564-images.build/build-r0564-cmp`), for boot 1's `tools/board_compare.sh`.
- **Deviation:** the spec's table names one `kernel8-r0564-f.img` for boots 2 and 5. The power-on diskette is a compile-time name, so there are two F images; the code is the same.

### 2.9 The run sheet

`docs/gate3/run_sheet.md` (Italian). It opens with the table kernel / nome log / esito da verificare.
- **Boot 0** first saves the RP2040's flash with the prepared picotool, with `sudo` (`picotool save -a -v <file>.uf2`, from its own `help save`); it then reflashes and boots `kernel8-r0559-shipped.img`.
- **Boot 1** opens the Shell with the keyboard, as the host observation established. A keyboard double-click was not tried on the host; the sheet gives the menu route and the Q16 (b) fall-back.
- **Boot 4** asks for his approval of the glyphs, and is read for rule L with the menu open.
- **Boot 5** asks him to copy the two Eon diskettes to the card.

### 2.10 Deviations from spec revision 3

1. **Two F images** instead of one (2.8).
2. **The font's comparison output** is `docs/gate3/font_compare_out.txt`, where the font branch committed it; spec 7 named `docs/`. T-FONT reads it there.
3. **T-SWAP is built twice** (F and hash forms). Spec 10.2 names one file; the hash form is the only way to show C-4 at build time.
4. **The two mutant runners are DISABLED in ctest** and run by name, as R0562's are (spec 10.1 says so). The other tests are in `verify`.

### 2.11 Open items

- **The board sitting** (Francesco's): boots 0, 1, 2, 4, 5 per the run sheet. The images are ready, not placed.
- **R0564's declared patches must be re-cut** by any later commit that edits `src/hal/rpi4/main.c`, the board CMakeLists or the three `include/aminds` headers, including a rebase onto a moved `main` at the freeze; their pins (`R0564_DECLARED`, `R0549_PINS`) move with them.
- **R0562's `check_r0562_instrument.sh` P3c and P3d** are pre-merge rules that cannot pass on any merged tree (2.7). This is not R0564's to change; recorded.
- **RP2040 firmware hashes (R-DM-FWHASH):**
  - the old flash is to be saved at boot 0;
  - the new firmware is `d9753901…`;
  - the unmodified rebuild is `f65bab8c…`;
  - R0472's recorded firmware is `b7de1f53…`.
- **R-DM-COST:** computed +340..375 µs a field with the menu open, and 680..750 µs in the field of the open; boot 4 measures it (his "a: sì, anche aperto").
- **R-DM-STOPFRAME, R-DM-SINGLEBUF (as A1.9 restates it), R-DM-CP437, R-DM-FONTCMP, R-DM-CALFONT, C-DM1:** unchanged.
- **The log grammars** against a capture with the new tokens (`kbd_host`, `kbd_host_reserved`, `dm_*`, `[R0564]` lines): after boot 1.
- **Spec revision 3 section 14 item 5:** after a refusal, Esc, then F12, the old refusal text shows again. This is the literal ADR D3.4; his eye judges it at boot 4.
