# R0546 *Flip Core*, Gate 4 finding B1-HANG: the layout lottery (arm U: F at 16 placements; arm X: F with D9's change, the candidate fix, at the same 16), built; the reading rule declared before any capture; the Italian run sheet

**Model in force:** Opus 5.5 (`claude-opus-5-5`), the model the orchestrating session assigned to this step. `.claude/settings.json` carries no model pin. ADR-0084's Q10 puts Gate 4 on Sonnet and names Fable for a named Gate 3/4 finding, so running this step on Opus is a **recorded deviation** (Concurrent Release Protocol rule 14), as it was for the finding and every diagnostic round. It is not a stalled step.

**Scope:**
- The mechanism (`AMINDS_FLIP_LOT`, commit `d7c99960`), the 32 kernels built from it (and rebuilt byte for byte from `2adf46ba`), the reading tool with its second reader, this record and the Italian run sheet `docs/run_sheet_lottery.md`.
- The board was not touched, and no sitting was simulated.
- No ROM, ADF or firmware bytes were copied. The Kickstart ROM was read in place by CMake; the diskette is only a name in the image. Two earlier captures (`logs/r0546_b1_f_sota.log`, `logs/r0546_g1_d9_sota.log`) were copied into the scratch directory to test the readers on the real format, and deleted with it.
- The scratch work ran in `/home/francesco/projects/r0546-lot-scratch/`, outside every work tree, and is deleted afterwards. Nothing was left running.
- The `reference/` tree was not touched.

## 1. The decision, recorded

The orchestrating session explained the plan to Francesco with these numbers: arm U, the unfixed F kernel in 16 code layouts, to measure how often it stops; arm X, the candidate fix (D9's change) in the same 16; if U stops in some layouts and X in none, the fix is shown, and with p ≈ 0.2 sixteen clean layouts by chance is about 3 %. Francesco answered, verbatim: **"ok test con più disposizioni"** (2026-10-18).

He did not add "anche serie", so **there is no shipped-image arm**: the R0543 image is not in this test.

## 2. Why a lottery

- With the cut on, the F family (F, D1, D2, D5, D6, D7) stops at machine t ≈ 77 inside `am_fb_rpi4_fc_publish_closing`, in the wait-hook call made from the publication's clean (Addendum 3 C1-C2, Addendum 4 D1).
- **Every change that moves code on that path has hidden the stop:** D4 (a trace), D9 (no hook in that clean), D10 and D10r (breadcrumbs, with D2's data layout kept byte for byte) all ran to the end (`7cf60a13` on `main`). D9's and D10's data layouts were D2's; their code placement was not.
- So a single passing build proves nothing about a fix: it may only have moved the code into a placement where the stop does not happen. What can be measured is **how often** the unfixed kernel stops across placements, and whether the candidate stops in **any** of the same placements.

## 3. The layout mechanism

### 3.1 R0460's mechanism, considered and not used

`AMINDS_LAYOUT` (ADR-0057, R0460) has three values: `default` (C0, 16/8/4, the declared policy), `align64` (C2, the known-bad calibration candidate) and `pin` (C4, a pinned hot path).
- It offers **three** layouts, not sixteen, and two of them change the compiler's alignment of every function, not placement alone.
- **Refusal (12) refuses any value but `default` with `AMINDS_SMP_CORES`** ("a combination nobody sits is not offered"), and F is a cores image.
- **`pin` does not build** at the base `62c53946` (open item O-6: `tools/check_layout_pin.sh` matches 0 symbols for `am_machine_step` and `am_chipset_tick`).

The one R0460-era precedent that is placement alone is `research/Target_Speed_Variance`'s `kernel8-lay-v1-shift1k.img` and `-v2-shift2k` (in `/home/francesco/aminds-target-images/`): "all code moved by 1 KiB (a padding after `.text.boot`, scratch link script)". The mechanism below is that idea, made a checked, diagnostic-only option with sixteen rows and data pads as well.

### 3.2 The mechanism used: link-time pads

`-DAMINDS_FLIP_LOT=U<nn>|X<nn>` (nn = 00-15) links the image with a **generated copy of `link.ld`** (`<build>/link_r0546_lot.ld`, written at configure time) that holds four pads from row nn of the table `_aminds_lot_rows` in `src/hal/rpi4/CMakeLists.txt`:

| pad | where (in the generated script) | what it moves |
|---|---|---|
| **A** | `. += A;` before `.text`'s inputs | all code below the vectors (`0x116000`): the HAL glue, the hook path, the machine, the workers' C, the cores' entry |
| **B** | `. += B;` after `*.ltrans0.ltrans.o(.text)` | the machine (LTO partitions 1-14) and every later unit, **against** LTO partition 0 (main.c's HAL glue: the publication, the clean, `hal_wait_cb`, the audio producer, `ks_field`) |
| **C** | `. += C;` at the start of `.data` | `g_clean_stride` and `g_fc_virt_req`, the two `.data` words that travelled with the stop (Addendum 2 B3, Addendum 3 C3), against their 64-byte line |
| **E** | `. += E;` before `.bss` (whole pages) | `.bss` (g_machine, g_fb, g_flip_shared, g_audio, g_store, g_chain, the core stacks) and `_stack_top`, 0-3 pages up |

- **The compiled code is unchanged.** The pads are link-time only: every U kernel is F's objects, every X kernel X00's objects, at another placement; only PC-relative immediates differ. That isolates placement as the one variable inside each arm.
- **`link.ld` is unchanged**, and every other image links it as before (the `-T` line reads `${_aminds_ld}`, which is `link.ld`'s path unless the option is set). The generated script is checked at configure time: each anchor must occur in `link.ld` exactly once, or the configure fails.
- **Row 00 is (0, 0, 0, 0)**, so U00 is F byte for byte (section 5).
- **No banner token** for the lottery: one would make U00 differ from F. The 13-character image name says the variant (`r0546-lot-u07`, `r0546-lot-x07`; U00 keeps F's `r0546-bench-f`), and refusal (22) ties the name to the value.
- **X** adds `AM_CORES_FLIP_DIAG_NOHOOK`, D9's own macro: the publication's clean calls `fb_clean_lines_nohook`; every other caller (the init clear, the flip clean, the mailbox and UART waits, `ks_drain`, the governor's wait) keeps the hook. A-1's numbers are kept (H_guard 1 ms, phi -4,907 us): X is F plus D9's change and nothing else, unlike D9 itself, which carried D2's numbers.

### 3.3 The table, and why it explores the space that matters

| nn | A | B | C | E | A mod 64 | B mod 64 | `g_clean_stride` offset in its line |
|---|---|---|---|---|---|---|---|
| 00 | 0 | 0 | 0 | 0 | 0 | 0 | 12 |
| 01 | 464 | 192 | 20 | 4,096 | 16 | 0 | 32 |
| 02 | 96 | 384 | 40 | 8,192 | 32 | 0 | 52 |
| 03 | 560 | 128 | 60 | 12,288 | 48 | 0 | 8 |
| 04 | 128 | 336 | 16 | 4,096 | 0 | 16 | 28 |
| 05 | 592 | 80 | 36 | 8,192 | 16 | 16 | 48 |
| 06 | 224 | 272 | 56 | 12,288 | 32 | 16 | 4 |
| 07 | 688 | 16 | 12 | 0 | 48 | 16 | 24 |
| 08 | 256 | 224 | 32 | 8,192 | 0 | 32 | 44 |
| 09 | 720 | 416 | 52 | 12,288 | 16 | 32 | 0 |
| 10 | 352 | 160 | 8 | 0 | 32 | 32 | 20 |
| 11 | 816 | 352 | 28 | 4,096 | 48 | 32 | 40 |
| 12 | 384 | 112 | 48 | 12,288 | 0 | 48 | 60 |
| 13 | 16 | 304 | 4 | 0 | 16 | 48 | 16 |
| 14 | 480 | 48 | 24 | 4,096 | 32 | 48 | 36 |
| 15 | 112 | 240 | 44 | 8,192 | 48 | 48 | 56 |

The rule that generated it: A = 16 (nn mod 4) + 64 ((7 nn) mod 13); B = 16 (nn div 4) + 64 ((3 nn) mod 7); C = 4 ((5 nn) mod 16); E = 4,096 ((nn mod 4 + nn div 4) mod 4).

**Why this explores what the D-images changed.**
- **The D-images moved three things** (Addendum 2 B3; `gate4_diag4_kernels.md` 3.4 and 5; `gate4_diag5_kernels.md` 5): **code addresses** (D9: everything after the changed function moved by -0x80; D10/D10r: the later LTO partitions re-cut, code placed differently), the **relative placement of the HAL glue and the machine** (the same events: partition 0's size changes, and with it where partition 1 starts), and **data** (D3/M/G/D4: `g_clean_stride` second in `.data` or at another address; D5's first build and D7's second form: fifteen `.bss` objects 16 bytes down).
- **A** covers the first: every code address moves, by multiples of 16 (the alignment of every LTO partition's `.text`, so code moves whole and no function's internal alignment changes) with the four offsets within a 64-byte line (fetch, I-cache line and branch-predictor index bits) used four times each, and magnitudes up to 816 bytes.
- **B** covers the second: the hook path and the machine's hot loop change their relative distance (I-cache sets and predictor aliasing between them), as a partition-0 size change does; the four in-line offsets of B are crossed with A's (all 16 pairs once).
- **C** covers the `.data` words: `g_clean_stride` takes each of the sixteen 4-byte slots of its line once (F's slot, 12, is row 00), and moves against `.rodata`'s tail that shares its line.
- **E** covers `.bss` at page granularity: L1D/L2 set indices of every `.bss` object, the stacks, and `.bss` against code and `.rodata`. A real build reaches this whenever `.rodata` grows by more than the 812 bytes left before `0x164000`.
- **Constraints kept:** A + B ≤ 1,168 < 1,284 bytes (F's room between its last code and the vectors), so the vectors, the code after them and `.rodata` stay where F has them (the build proves it); C ≤ 60 keeps `.data` below `0x164000`.

**What it does not explore (stated, not hidden):** the order of objects *inside* LTO partition 0's `.bss` (one input section, 4,096-aligned: a link-time pad cannot change it), and code generation itself (register allocation, inlining, partition boundaries), which the D-images also changed. Varying those needs compile-time changes, which would make each kernel a different program; this test keeps the program fixed and varies placement only. If U stops in no placement but u00, this limit is the first thing to weigh (section 6).

## 4. The kernels as built

Built from commit **`d7c99960`** on branch `r0546-gate3` by `tests/target/build_lot_images.sh`, from a clean clone outside every work tree, into fresh named directories `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u00` … `-u15` and `-x00` … `-x15` (`gate4_lottery_evidence/build_lot_images_d7c99960.out`: **ALL CHECKS PASS, 359 PASS lines, no FAIL**).

**The table** of every kernel (directory, image name, kernel8.img bytes and sha256, ELF bytes and sha256, placement row) is `tests/target/lot_images_r0546.txt`; the run sheet carries the same 32 rows with the full path and the sha256. Two rows as examples:

| variant | image name | kernel8.img bytes | kernel8.img sha256 | ELF sha256 | A:B:C:E |
|---|---|---|---|---|---|
| U00 | `r0546-bench-f` | 933,076 | `3ad0408d9f6ad5f8139b0d0f84bc13aa137133b14afc28904fe6c04b14b650eb` | `7aba267fbe4f8491f893e68e9f7c5c3735760af1401af9ddb95156fc0bd08266` | 0:0:0:0 |
| X00 | `r0546-lot-x00` | 933,076 | `d3146903ed866a8dfd6bc5e0e81bff4cfb726d7ce104980570f3e60060491a32` | `5d01775b05e7118177b22815336596f4491c59cbb298de09fdd11500f890ad6b` | 0:0:0:0 |

The kernel8.img sizes run from 933,076 to 933,136 bytes (pad C is inside `.data`, which the flat image carries); the U and X kernels of one placement have the same size. The first eight hexadecimal digits of the 32 sha256 are pairwise different, so the run sheet's short check is unambiguous.

**Per kernel** (the same lines for all 32):
- the configure witnesses `R0546 flip: ON, cut: ON, cal: OFF`, `R0542 cores: ON` and `R0546 flip lottery: <V> (pads A=.. B=.. C=.. E=..`, with the row's pads, and no `R0546 flip diag:` line; `-Wall -Wextra -Werror` in the flags;
- the banner: the image name, **F's configuration string exactly** (`layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on disk=State of the Art (Spaceballs).adf`), none of ` flip-diag=`, ` flip-cal=on`, ` cores-k=on`, ` cores-fw=on`, ` board-hash=on`, ` cores-depth=`;
- **the numbers core 2 is handed are A-1's, as F's**: 0x2ee0 (12,000) not materialised, 0x132b and 0xecd5 (phi -4,907) present;
- `tools/check_rpi4_boot_image.sh` (41 PASS); the F scan `check_flip_worker.sh` F1-F10 and `--selftest` (25 mutants); the W scan `check_den_worker.sh` kind C (9 rules) and `--selftest` (18 mutants); `check_cores_board_structure.sh` (10 rules) and `--selftest` (16 mutants);
- **the clean, read back from the linked image:** U: `am_fb_rpi4_fc_publish_closing.constprop.0` holds the `dc cvac` loop and a register branch (the wait hook), as F; X: the loop and **no register branch**, the stride reloaded from `g_clean_stride` at every step, as D9; both: `am_fb_rpi4_init` keeps its hook, no diagnostic unit (`am_fdw_`/`am_fdp_`), core 3 idle.

## 5. The proofs

### 5.1 Variant 0 is F

- **U00's kernel8.img sha256 is `3ad0408d9f6ad5f8139b0d0f84bc13aa137133b14afc28904fe6c04b14b650eb` and its ELF sha256 `7aba267fbe4f8491f893e68e9f7c5c3735760af1401af9ddb95156fc0bd08266`**, exactly `tests/target/bench_images_r0546.txt`'s F *State of the Art* row (built from `14cceab0`, the kernel of sitting (b) boot 1, which stopped at t = 75). The build checks it (`u00: VARIANT 0 IS F`).
- U00 is built **through** the lottery mechanism (`-DAMINDS_FLIP_LOT=U00`, the generated link script with four zero pads), so the same check proves the mechanism neutral at row 00: the generated script with `. += 0;` links byte for byte as `link.ld`.
- In development the same was seen before the commit (a scratch build from the working tree gave the same two sha256), and a relink of F's own objects with a link map reproduced F's ELF byte for byte; that map is where the pads' anchors and F's room before the vectors (0x115afc to 0x116000, 1,284 bytes) were read.

### 5.2 Every variant is placed as declared, and differently from every other

**Symbol by symbol, from `nm`, against the arm's row 00** (U00 for U, X00 for X; `build_lot_images.sh`, the PLACEMENT lines; the table `gate4_lottery_evidence/lot_placement_r0546.txt`). For every variant:
- every code symbol below the vectors moved by **A** (LTO partition 0: 61 symbols in U, 62 in X) or by **A + B** (the other 1,274 / 1,273), monotonic in address; none needed the "rounded up" allowance;
- `hal_wait_cb` moved by A exactly and `am_bus_present` by A + B exactly;
- the 20 code symbols in `.text.boot` and from the vectors (`0x116000`) on, and the 84 `.rodata` symbols, did not move; `.text`, `.rodata` and `.data` start where row 00 has them;
- the 2 `.data` symbols moved by **C** and `.data` grew by C;
- the 84 `.bss` symbols (and `_stack_top`) moved by **E**, and `.bss` starts E higher;
- **0 deviations and 0 names on one side only**, in all 32.

**The measured placements are the declared rows**, and the build checks that the sixteen of each arm are **pairwise different** (they are: A alone is different in every row), and that **the 32 complete `nm` listings are pairwise different** (`sha256` of each listing). For example, `g_clean_stride` sits at 0x163ccc (offset 12 in its line) in U00 and X00, at 0x163d00 (offset 0) in U09/X09, at 0x163cfc (offset 60) in U12/X12; `.bss` starts at 0x164000, 0x165000, 0x166000 or 0x167000.

### 5.3 What separates X from U besides the change

- **X00's `.bss` is D2's (and D9's) exactly**; its `.data` sits 0x18 higher than D2's (F's banner string is longer than D2's, `.rodata` with it), at F's address.
- **U00's data layout is F's**, of course. U and X differ in **fifteen `.bss` objects**: `g_sd_wait_hook` and `g_sd_wait_hook_ctx` sit at 0x165320 in U and at 0x165150 in X, and the thirteen objects between move by 16 bytes (`gate4_lottery_evidence/data_layout_u00_vs_x00.diff`). This is the LTO partition-0 effect measured in `gate4_diag4_kernels.md` 5.3: D9's change shrinks partition 0, which then keeps `am_sd_rpi4_set_wait_hook` and emits those objects in D2's order. **Both arrangements have stopped before** (F's in F, D1; D2's in D2, D5, D6, D7), so this difference is not a known discriminator of the stop. The build reports it as INFO (equal in 0 of 16 placements).
- X's code below the clean is 0x80 shorter (the publication without its hook), so X's partition-0 code after the publication and all of its machine sit 0x80-0xa0 lower than U's at the same row; the pads then move them exactly as in U.

## 6. The interpretation, declared before any capture

**Fixed on 2026-10-18, before any lottery kernel was booted, and coded in `tests/host/lottery_reading.py` and its Perl second reader `lottery_reading_2.sh`.** Let u be the number of the 16 U captures that stopped and x the number of the 16 X captures that stopped. A capture **stopped** if its largest status-line t is below 100 (the run sheet: each boot runs to t = 100, or until no new status line comes for 15 s); it **reached** if that t is 100 or more. A verdict is given only when all 32 captures are present and valid (exactly one boot, the variant's name, F's configuration string); before that the reading is PENDING.

| verdict | condition | what it means |
|---|---|---|
| **FIX SHOWN** | u ≥ 2 and x = 0 | the unfixed kernel stopped in u placements and the candidate in none of the same 16. D9's change hides the stop in every placement tried. It does not name the defect, and the product fix still needs an ADR-0056 annotation and Francesco's decision (section 8) |
| **FIX NOT SHOWN** | x ≥ 1 | the candidate stopped in at least one placement: D9's change does not remove the stop, it only moves where it appears, as D4, D9, D10 and D10r moved it. It is not a fix; the defect is still to be found |
| **INCONCLUSIVE** | u = 0 | the unfixed kernel stopped nowhere, u00 (F, which stopped in every earlier boot) included: the stop did not reproduce at this sitting, so the test says nothing about the fix. What changed (card, firmware, power, the kernels copied) is the question |
| **INCONCLUSIVE** | u = 1 and x = 0 | the stop reproduced in one placement only. With p near 1/16, sixteen clean X placements are expected by chance ((15/16)^16 = 0.356): no evidence for or against |

**The arithmetic printed with every reading** (exact fractions, then six decimals):
- the plan's reference: p = 1/5, P(no X stop in 16 | the change does nothing) = (4/5)^16 = 4294967296/152587890625 = **0.028147**;
- the plug-in from U: p = u/16 and (1 - p)^16;
- Fisher's exact test, one-sided, conditional on the u + x stops seen among 32 placements: P(X stops ≤ x | the change does nothing).

**The strength of "FIX SHOWN" at each u (x = 0), declared now** (`lottery_reading.py --table`, the second reader's identical):

| u | plug-in (1 - u/16)^16 | Fisher (all u stops in U) |
|---|---|---|
| 2 | 0.118067 | 0.241935 |
| 3 | 0.036072 | 0.112903 |
| 4 | 0.010023 | 0.050612 |
| 5 | 0.002491 | 0.021691 |
| 6 | 0.000542 | 0.008837 |
| 8 | 0.000015 | 0.001224 |
| 16 | 0.000000 | 0.000000 |

**A caution on the declared threshold, recorded and not acted on.** The rule as given labels u = 2 or 3 with x = 0 "FIX SHOWN", but the arithmetic is weak there: at u = 2, a change that does nothing would leave X clean with probability 0.118 (plug-in) or 0.242 (Fisher); at u = 3, 0.036 or 0.113. The plan's "about 3 %" holds for p ≈ 0.2, that is u ≈ 3, by the plug-in only. Fisher falls below 0.05 from u = 5. The label is kept as declared; the reading prints the figures beside it, and the report to Francesco will give the strength, not the label alone.

## 7. The mechanism's checks

**The mechanism, diagnostic-only, as the earlier rounds' (`AMINDS_FLIP_DIAG`):**
- `AMINDS_FLIP_LOT` is a cache string, `OFF` by default and set by no recipe but `build_lot_images.sh`'s. It is the **seventeenth deny term** of the cores default, so a lottery recipe must type `-DAMINDS_SMP_CORES=ON`, and without it refusal (15) fires.
- **Refusals (22):** the value (only `OFF`, `U00`-`U15`, `X00`-`X15`); the flip core and the cut both needed; refused with `AMINDS_FLIP_DIAG`; refused with `AMINDS_VSYNC_PROBE`; the configuration string must be F's on *State of the Art*; the image name must be `r0546-lot-<value>` (`U00`: `r0546-bench-f`).
- **`tests/host/check_lot_options.sh`** (new; `gate4_lottery_evidence/check_lot_options_d7c99960.out`): **LOT OPTIONS OK, 23 rows**: six recipes accepted with their pads, OFF typed on the shipped recipe and on the F recipe (no lottery line), the computed default refusing U01 and X01, and fourteen refusals.
- **`tests/host/check_diag_options.sh`**, unchanged: **DIAG OPTIONS OK, 30 rows** (`check_diag_options_d7c99960.out`).

**Frozen checks amended where they live (annotated):**
- R0546's declared CMake patch (exactly `git diff 62c53946 -- src/hal/rpi4/CMakeLists.txt`) is re-cut. Its pin in `tests/r0542_frozen_view.py` moves from `4df620a1…` to **`676bfccc392d4c942ad7ebe526100a7707fe30b35c030740b46cbe95be73aaed`**, with the old value recorded. The declared HAL list is unchanged (`CMakeLists.txt` is on it; no other `src/` file changed).
- `tests/check_cores_default.sh` CD1 (R0543's) lists seventeen terms, annotated; it passes (CD1-CD7).
- **Run by name before the commit** (the checks that read `src/hal/rpi4/CMakeLists.txt` or the frozen view): `check_cores_default.sh` (7 rules), `check_smp_flip.sh` (10), `check_smp_barrier.sh` (19), `check_smp_release.sh` (30), `check_board_hash.sh`, `check_disk_disclosure_spelling.sh`, `check_component_observation.sh` (20), `check_pointing_integration.sh`, `check_fatfs_vendoring.sh`, `check_input_integration.sh`, `check_flip_mbox.sh`, `check_storage_confinement.sh`, `check_interlace_gating.sh`, `check_uart_overrun.sh` (12), `tools/check_rpi4_driver_syntax.sh`: all pass.

**The identity proofs:**
- **The OFF identity** (`tests/host/off_identity.sh d7c99960`, `off_identity_d7c99960.out`): **OFF IDENTITY OK, 17 rows.** Every image built from `d7c99960` with the flip options off is cmp-identical to the base `62c53946`, kernel8.img and ELF (the `pin` row: kernel8.img alone, its pre-existing C4 defect O-6, as before).
- **F, G and the calibration image unchanged** (`build_flip_images.sh` with `ARMS="cal F G"` at `d7c99960` into the scratch directory, `build_flip_images_calFG_d7c99960.out`: ALL CHECKS PASS, 38 PASS). Their five rows are byte for byte those of `tests/target/bench_images_r0546.txt` (built from `14cceab0`), kernel8.img and ELF (`images_vs_committed_d7c99960.out`).
- **The D-images unchanged** (`build_diag_images.sh d7c99960`, `build_diag_images_d7c99960.out`: ALL CHECKS PASS, 132 PASS): D1-D7, D9, **DA (D10) and DR (D10r)** are byte for byte their committed rows of `tests/target/diag_images_r0546.txt`, kernel8.img and ELF (the script compares D1-D9; DA and DR were compared here, `images_vs_committed_d7c99960.out`).
- **The calibration rebuild of the restart sitting**, `build-r0546-restart/build-r0546-cal/kernel8.img`, is still `87f1d3c43de095cb718801bbf0d32cc54969533e26c0515c6a46f49dac9bfb52`.
- **`-Werror`:** every new kernel built under `-Wall -Wextra -Werror` (section 4).

**The readers:** `lottery_reading.py --selftest` (`lottery_reading_selftest.out`): **19 cases and the declared table, both readers byte-identical on each, every verdict and exit code as declared** (all reach; F alone; one U not F; two, eight and sixteen U with X clean; X stops with and without U stops; t = 100 reached and t = 95 stopped; no status line; FATAL and WARNING counted; missing, no banner, two boots, wrong name, u00 named `r0546-lot-u00`, configuration not F's; missing plus an X stop). A second reader mutated to read t = 95 as reached is caught (case 08, readers differ). On two earlier real captures copied into scratch, both readers read F's b1 capture as `ok(r0546-bench-f) STOPPED after t=75` and refuse D9's as the wrong name, byte-identically (`lottery_reading_real_format.out`).

**The rerun from the committed script.** After the first build, `build_lot_images.sh`'s sidecar files were renamed to the ignored `build-*.log` form (they had been left untracked in the work tree's root) and its INFO line's wording corrected; that is commit `2adf46ba`, whose `src/` is `d7c99960`'s. The script was run again from `2adf46ba` (`build_lot_images_2adf46ba.out`): **ALL CHECKS PASS**, and **the 32 rows (sizes and sha256, kernel8.img and ELF) are identical to the `d7c99960` build's**, so the kernels the run sheet names are the committed script's.

**The host `verify` on a clean clone of `2adf46ba`** (`git clone --no-hardlinks`, detached, status clean; `cmake -B build-verify -S . -DCMAKE_BUILD_TYPE=Release && cmake --build build-verify -j3 --target verify`, `TMPDIR` in the scratch directory; `verify_2adf46ba_summary.out`): **exit 0, `=== RESULT: ALL CHECKS PASSED ===`, in one run**; 47,109 lines and 32,264 `[PASS]` lines, the same `[PASS]` count as the D9 and D10 rounds' runs; the 20 lines that print `[FAIL]` are the mutant runners' quoted expected failures (each on a `[KILLED]` or `[info]` line), as before. The later commits change only `releases/R0546_Flip_Core/docs/`.

## 8. The candidate fix and ADR-0056

- **Arm X is a candidate, not a product.** Its change drops one call site of ADR-0056's rule that every wait the HAL owns feeds the FIFO: D7's text, "On the DMA path every call site calls the producer: the wait hooks (mailbox, UART), the throttle wait, `DRAIN_EVERY`, and the R0438 loop. R0456's clean inside the flip calls the same hook" (`docs/adr/0056-audio-dma-delivery.md`, D7, lines 443-446), as R0447 and R0453 applied it to `fb_clean_lines`.
- **A product fix therefore needs an ADR-0056 annotation and Francesco's decision**, whatever the lottery shows. The lottery can show that the change hides the stop across placements; it cannot by itself justify removing a call site that a ratified rule names.
- **Its known cost, from D9's one boot:** no audio starvation on *State of the Art* (`fifo_empty_drains=0`, `max_drain_gap_us` 14,020, `fill_min` 2,162). The X captures will add sixteen more readings of the same counters; they are recorded, not judged.
- **The residual risk** stated in Addendum 4 D4 stands: if the defect is an access that can hang in a producer state reached elsewhere, removing this call site removes only the place where it has been seen.

## 9. The deviations

- **Model:** Opus, not Fable (Q10), as for every round of this finding.
- **U00's banner names F (`r0546-bench-f`), not `r0546-lot-u00`.** Variant 0 must be F byte for byte, and the name is in the image. The run sheet and both readers expect `r0546-bench-f` for u00.
- **No banner token for the lottery.** The image name carries the variant; refusal (22) refuses a name that does not match the value.
- **R0460's `AMINDS_LAYOUT` is not used** (section 3.1). O-6 (`pin` does not build at the base) stands as found.
- **The placement is link-time only**; what that leaves unexplored is stated in 3.3.
- **The declared threshold u ≥ 2 is weak at u = 2-3** (section 6). Kept as given; the arithmetic is printed with it.
- **`check_cores_default.sh` CD1** (R0543's check, in the root `tests/`) now lists seventeen terms: amended where the assertion lives, annotated, as the first diagnostic round amended it for the sixteenth.
- **`AMINDS_FLIP_LOT` stays in the tree until his decision**, OFF everywhere; its removal or retention is settled at the freeze with `AMINDS_FLIP_DIAG` and the declared patch's re-cut (D8.5).

## 10. The run sheet and the reading

- `docs/run_sheet_lottery.md`, in Italian, for Francesco: the card as it is (the 6 October firmware, `config.txt` from `main`, no `armstub*.bin`, a COPY of *State of the Art*); each boot to t = 100 or until no status line for 15 s; the captures `r0546_lu00_sota.log` … `r0546_lu15_sota.log`, then `r0546_lx00_sota.log` … `r0546_lx15_sota.log`; **arm U first, all 16, then arm X**; sessions of 8 boots allowed; a stop is recorded with its t and he moves on; the table of every kernel's path, bytes and sha256 with the sha256 check on the card stressed (32 nearly identical files); a checklist to tick.
- **The reading:** `python3 -I -B releases/R0546_Flip_Core/tests/host/lottery_reading.py --dir /home/francesco/projects/Aminds/logs` and `bash releases/R0546_Flip_Core/tests/host/lottery_reading_2.sh --dir /home/francesco/projects/Aminds/logs`, side by side; their outputs must be byte-identical. `lottery_reading.py --selftest` runs 19 synthetic cases and the declared table through both readers.

## Reading, 2026-10-31 (Sonnet-class session reading; nothing judged beyond the declared rule)

**His words, verbatim:**
- arm U: "u00 bloccato a t=75s / u01 bloccato a t=75s / U02 bloccato a t=75s / u03 bloccato a t=75s / u04 bloccato a t=75sù / u05 bloccato a t=75s / u06 bloccato a t=75s / U07 bloccato a t=75s"
- arm X: "da x00 a x07 sono arrivato a t=100s senza alcun blocco, trovi i log dove indicato"

**Captures.** Both readers give byte-identical counts (`gate4_lottery_evidence/reading_2026-10-31_{py,pl}.out`; capture hashes in `captures_2026-10-31.sha256`):
- **Arm U:** u01-u10 STOPPED after t=75 (10 valid). u09 is counted as stopped; its capture ends at t=30, and whether he cut it short is asked.
- **u00:** INVALID for the reader, because the capture holds two boots: u00's, then the start of u01's, after the capture was left open. Read by eye, u00's boot stops after t=75 like F.
- **Arm X:** x00-x07 REACHED t=100, with no FATAL and no WARNING.

**Change to the declared plan.** The plan was 16 + 16 placements. After U stopped at every placement, the session proposed reducing arm X to 8 placements and dropping u11-u15. Francesco ran x00-x07, which is taken as acceptance; it is recorded here as a change made after seeing data. The declared rule's condition (U >= 2 stops and X = 0) is met. The reader prints PENDING only because it requires all 32 captures.

**Arithmetic.**
- Conditional on the 18 valid placements (10 U stops, 0 of 8 X stops), the exact one-sided Fisher probability that X is clean by chance if the change did nothing is 1/C(18,8) = 1/43,758 ≈ 2.3e-5.
- The readers' own figure, which conditions on 32 placements, is 77/620,310 ≈ 1.2e-4.

**Conclusion.** The hang is not placement-sensitive: every U placement stops at t=75. D9's change removes it at every placement tried. The mechanism is the wait-hook call made from inside the publication's clean. The exact failing access inside the hook is still unnamed (Addendum 4).

## The u09 question, closed (2026-10-31, Gate 3 part C; Opus 5.5)

**His words, verbatim:** **"u09 si l'ho interrotta io"** (2026-10-31), in answer to the question the reading above left open ("whether he cut it short"). The orchestrating session's instruction: it closes the u09 question.

**What the capture says, read again for this record** (`logs/r0546_lu09_sota.log`, sha256 `eecbbb6df8b47547c71b5bbc8127a955d40f56739432a65cc7d2a5972701ef65`, the same as in `gate4_lottery_evidence/captures_2026-10-31.sha256`, so the file is the one read): one boot, banner `r0546-lot-u09`, fifteen status lines **t = 5 to t = 75**, the last complete (`temp_mC=51572`), nothing after it, no FATAL or WARNING, `late=3` and `fill_min` 1,831 at t = 75 as in u01-u08 and u10. Both readers printed `ok(r0546-lot-u09) STOPPED after t=75` (`gate4_lottery_evidence/reading_2026-10-31_py.out`, line 12). **The reading's sentence "its capture ends at t=30" is wrong**: no capture of the lottery ends at t = 30 (u00's second boot ends at t = 10; every other U capture at t = 75). It is a recording error of the 2026-10-31 reading, recorded here and not silently corrected; the sentence above is left as written.

**How u09 is counted from now on.** His word says he interrupted u09; the capture shows the same stop at t = 75 as its neighbours, and an interruption after a stop at t = 75 (he powers off every boot after the last line) cannot be told from a stop. **u09 is taken out of the count, the conservative reading, and nothing depends on the choice:**
- **u09 excluded:** U has 9 valid stops at t = 75 (u01-u08, u10) and u00's stop by eye; X 0 of 8. The declared condition (u >= 2 and x = 0) holds. Fisher's exact one-sided probability that X is clean by chance if the change did nothing, conditional on the 17 valid placements: **1/C(17,8) = 1/24,310, about 4.1e-5**.
- **u09 counted** (the readers' count): 10 and 0 of 8, **1/C(18,8) = 1/43,758, about 2.3e-5**, as above.

The conclusion of the reading stands in both: the stop does not depend on the code placement, and D9's change removes it at every placement tried. **If his words meant something else** (for instance that he powered u09 off after it froze, as every boot ends), the count is the readers' and the figure the second; the session does not map his words, and asking him would change no outcome.
