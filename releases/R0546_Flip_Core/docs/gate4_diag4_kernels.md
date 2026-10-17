# R0546 *Flip Core*, Gate 4 finding B1-HANG, option A, the fourth round: the diagnostic kernel D9 (no wait hook in the publication's clean), built; D8, held (it cannot keep D2's layout); the Italian run sheet

**Model in force:** Opus 5.5 (`claude-opus-5-5`), the model the orchestrating session assigned to this step. `.claude/settings.json` carries no model pin. ADR-0084's Q10 puts Gate 4 on Sonnet and names Fable for a named Gate 3/4 finding, so running this step on Opus is a **recorded deviation** (Concurrent Release Protocol rule 14), as it was for the finding and the earlier rounds. It is not a stalled step.

**Scope:**
- **D9** built, checked and committed (`4da8513d`), with its Italian run sheet `docs/run_sheet_diag4.md`.
- **D8** built as specified in scratch, and **not delivered**: as specified it cannot keep D2's `.data`/`.bss` layout (section 5). Its code is kept as a patch in the evidence (`gate4_diag4_evidence/d8_candidate_vs_4da8513d.patch`), compiled into no tree. The choice among the options of section 5.4 is Francesco's.
- The board was not touched, and no sitting was simulated.
- No ROM, ADF or firmware bytes were copied. The Kickstart ROM was read in place by CMake; the diskette is only a name in the image.
- The scratch work ran in `/home/francesco/projects/r0546-diag4-scratch/`, outside every work tree, and is deleted afterwards. Nothing was left running.

## 1. The decision, recorded

Addendum 3 of `docs/gate4_finding_b1_hang.md` (C6) proposed D9 first, then D8, "his decision first". Francesco answered, verbatim: **"R0546: D9 e D8"** (2026-10-17).

## 2. Why D9

Addendum 3 C1-C2 placed core 0's stop inside `am_fb_rpi4_fc_publish_closing`, in `fb_clean_lines` on the closed buffer or in one of its 20 `g_wait_hook` calls (`hal_wait_cb`: the audio producer, then `kbd_input_poll`). C5 left two mechanisms:
- **(i)** `g_clean_stride` reads 0 and the loop spins forever;
- **(ii′)** the audio producer, called from the wait hook inside that clean, never returns (a register access or a cache operation that does not complete).

**D9 is D2 with the wait-hook call removed from the publication's clean, and only there.** Under (ii′) D9 runs past t = 80; under (i) it still stops, the stride being reloaded at every step as in D2. One boot tells them apart (C6).

## 3. D9 as built

### 3.1 The change

`am_fb_rpi4.c`, under `AM_CORES_FLIP_DIAG_NOHOOK` only (defined by `-DAMINDS_FLIP_DIAG=D9` alone):
- **`fb_clean_lines_nohook`**: `fb_clean_lines`' loop with the hook's counter and call removed. It keeps the same `dsb sy` before and after, the same `dc cvac`, and the same stride reloaded from `g_clean_stride` at every step (the asm's memory clobber forces the reload, as in `fb_clean_lines`).
- **`am_fb_rpi4_fc_publish_closing`** calls it in place of `fb_clean_lines`; the line is an `#ifdef … #else` pair, so the OFF view (`tests/r0542_frozen_view.py`) keeps the original line byte for byte.
- **Every other caller is unchanged:** `am_fb_rpi4_init`'s whole-allocation clear, `am_fb_rpi4_flip`'s clean (inlined into `ks_field`), the mailbox waits, `ks_drain`, the governor's wait and the UART waits all keep the hook.

The CMake mechanism is the earlier rounds':
- `AMINDS_FLIP_DIAG` gains the value **D9**. It is still `OFF` by default, set by no recipe, and the sixteenth deny term of the cores default, so a diagnostic recipe must type `-DAMINDS_SMP_CORES=ON`, and without it refusal (15) fires (`computed-default-refuses-d9`).
- **Refusals (21):** the value test admits `OFF|D1|D2|D4|D5|D6|D7|D9`; a new row refuses **D9 without `AMINDS_FLIP_CUT=ON`**.
- D9 defines `AM_CORES_FLIP_DIAG_HG12` and `AM_CORES_FLIP_DIAG_PHI0` (D2's numbers) and `AM_CORES_FLIP_DIAG_NOHOOK`.
- **D8 is not a value** (section 5): `-DAMINDS_FLIP_DIAG=D8` is refused as before (`r21-value-d8`).

**Frozen checks amended where they live (annotated):** R0546's declared CMake patch (`tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch`, exactly `git diff 62c53946 -- src/hal/rpi4/CMakeLists.txt`) is re-cut, and its pin in `tests/r0542_frozen_view.py` moves from `3f9e1a26…` to **`78b259842a053aaba09afcf7cf8cc481ad3a660f9c4c101c2af70e9f2d3bc8b8`**, with the old value recorded. The declared HAL list is unchanged (`am_fb_rpi4.c` and `CMakeLists.txt` are on it).

### 3.2 The kernel

Built from commit **`4da8513d`** on branch `r0546-gate3` by `tests/target/build_diag_images.sh`, from a clean clone (`gate4_diag4_evidence/build_diag_images_4da8513d.out`: **ALL CHECKS PASS, 99 PASS lines, no FAIL**). The table is also in `tests/target/diag_images_r0546.txt`.

| kernel | directory | kernel8.img bytes | kernel8.img sha256 | ELF bytes | ELF sha256 |
|---|---|---|---|---|---|
| **D9** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d9` | 933,052 | **`d2aedf4c3dce3d8827b9fa56148369e1a03323714505db1e59ef02edbe4480f8`** | 1,076,296 | `ac3f81ff0657c7d0096169ebc6739cb34f296b7f4e2747c6b21da6dcece270a8` |

- **The banner:** `r0546-diag-d9 [... smp=on smp-cores=on flip-core=on flip-cut=on flip-diag=D9 disk=State of the Art (Spaceballs).adf]`.
- It hands core 2 D2's numbers (the build's differential read-back: `0x2ee0` once, `0x132b`/`0xecd5` absent).
- **D1-D7 were rebuilt by the same run, and each is byte for byte its committed row** (D1-D3 from `eb88800e`, D4-D5 from `ff610562`, D6-D7 from `acc0cd23`; kernel8.img and ELF, sizes and sha256). The script now checks D6 and D7 against the table too.

### 3.3 The layout identity, proved

- **The build's comparison with D2 of the same run** (`build-r0546-diag-d9.layout.log`, copied as `gate4_diag4_evidence/layout_d9_vs_d2.out`):
  - **86 data symbols (nm types b, B, d, D), 0 differ in name, address or size**;
  - `.text.boot` (0x80000, 0xd8), `.text` (0x80800, 0x968e0), `.rodata` (0x1170e0, 0x4cbd1), `.data` (0x163cb4, 8 bytes), `.bss` (0x164000, 0x8a9000), all as in D2;
  - the 86 `.rodata` symbols, 0 differ.
- **The literal proof:** the `nm -n -S` listing filtered to types b, B, d, D is **byte-identical** in D2 and D9: 86 lines, sha256 **`069a6f0abe630e10d4fcfd8e045e4d85bdd5db8bc20163cb4763ab8ce3d7fac6`** for each (`gate4_diag4_evidence/nm_data_d2.txt`, `nm_data_d9.txt`). That is also the hash of the last round's `nm_data_d2.txt`, `nm_data_d6.txt` and `nm_data_d7.txt`: **D2, D6, D7 and D9 share one data layout.**

### 3.4 The machine code, read back

The build checks the clean on the linked ELF (`build_diag_images.sh`, the `d9` line):
- **`am_fb_rpi4_fc_publish_closing.constprop.0`** holds one `dc cvac` loop and **no register branch** (no wait-hook call). The loop is `dc cvac, x0; ldr w1, [x3, #3252]; add x0, x0, x1; cmp; b.hi` with `x3` = page 0x163000, so the stride is reloaded from `g_clean_stride` (0x163cb4) at every step (`gate4_diag4_evidence/d9_publication_clean.dis`).
- **`am_fb_rpi4_init`** keeps its clean with the hook (`dc cvac` and a `blr`).
- There is no diagnostic unit (no `am_fdw_`/`am_fdp_` symbol), and core 3 stays in `smp_idle` (no `cmp x21, #3`).

**Every function that differs from D2** (`gate4_diag4_evidence/d9_vs_d2_functions.out`; branch targets read as symbol plus offset):

| function | D2 | D9 | kind |
|---|---|---|---|
| `am_fb_rpi4_fc_publish_closing.constprop.0` | 184 insns | 152 | **the change** (no hook, no frame) |
| `handle_cmp_b_ix_dn`, `handle_cmpm_b`, `handle_eori_b_ai`, `handle_jsr_ix` (68000 instruction handlers) | 108, 196, 80, 112 | 112, 193, 80, 120 | register allocation: an LTO side effect, same semantics, `src/machine` untouched |
| `guest_run_kickstart`, `kernel_main`, `ks_on_start`, `smp_release_core` | | same length | code addresses only (the code after the publication moved by 0x80) |

**The handlers are precedented:** D6 differs from D2 in `handle_cmpm_b`'s length and D7 in `handle_cmp_b_ix_dn`'s, by the same LTO effect. The data layout is the controlled variable, as before; code generation outside the changed function is not, and cannot be with `-flto`.

## 4. The checks

**Per kernel**, everything the earlier rounds checked, unchanged (`build_diag_images_4da8513d.out`):
- the machine diff, empty; the `src/hal` files changed, all in the declared list;
- the configure witnesses; the banner tokens present and absent, the name and `disk=`; `-Wall -Wextra -Werror`;
- `tools/check_rpi4_boot_image.sh` (41 PASS);
- the F scan `check_flip_worker.sh` F1-F10 and `--selftest` (25 mutants); the W scan W9, `check_den_worker.sh` kind C (9 rules) and `--selftest` (18 mutants); `check_cores_board_structure.sh` (10 rules) and `--selftest` (16 mutants);
- the numbers core 2 is handed; the trace and the call (no `[R0546 TR]`; `fb_on_frame` keeps D2's call through the hook);
- **new:** D9's layout against D2 and its clean (3.3, 3.4). D9 adds no core-3 code, so the core-3 scan does not apply.

**The options** (`tests/host/check_diag_options.sh`, `gate4_diag4_evidence/check_diag_options.out`): **DIAG OPTIONS OK, 23 rows**.
- The recipes D1-D7 and D9 are accepted (D3 as D2 with the cut off).
- OFF typed on the shipped recipe gives the shipped configuration; the F recipe is unchanged.
- The computed default refuses D1, D7 and D9.
- Refusals (21): the values D3, D8 and D10; no flip core; the calibration image; D4, D5, D6, D7 and D9 each without the cut.

**The identity proofs:**
- **The OFF identity** (`tests/host/off_identity.sh 4da8513d`, `off_identity_4da8513d.out`): **OFF IDENTITY OK, 17 rows**. Every image built from `4da8513d` with the flip options off is cmp-identical to the base `62c53946`, kernel8.img and ELF (the `pin` row's pre-existing C4 defect: kernel8.img alone, as before).
- **F, G and the calibration image unchanged** (`build_flip_images.sh` with `ARMS="cal F G"` at `4da8513d` into the scratch directory, `build_flip_images_calFG_4da8513d.out`: ALL CHECKS PASS). The rows are byte for byte those of `tests/target/bench_images_r0546.txt` (built from `14cceab0`), kernel8.img and ELF (`flip_images_vs_committed_4da8513d.out`).
- **The calibration rebuild of the restart sitting**, `build-r0546-restart/build-r0546-cal/kernel8.img`, is still `87f1d3c43de095cb718801bbf0d32cc54969533e26c0515c6a46f49dac9bfb52` (`restart_cal_sha256.out`).
- **D1-D7 unchanged:** section 3.2.
- **`-Werror`:** every kernel built under `-Wall -Wextra -Werror`.
- **Run by name before the commit** (the checks that read the two edited files): `check_smp_flip.sh` (10 rules), `check_flip_mbox.sh`, `check_component_observation.sh` (20), `check_interlace_gating.sh`, `check_smp_release.sh` (30), `check_smp_barrier.sh` (19), `check_cores_default.sh` (7): all pass.
- **The host `verify` on a clean clone of `4da8513d`:** ALL CHECKS PASSED (section 7).

## 5. D8: built as specified, and why it is held

### 5.1 What was built

D8 as the brief specifies it, D7 plus:
- **Value crumbs** `{id << 32 | value, CNTPCT}` from a second recorder entry, `am_fdw_crumbv` (site: `mov x16, #id; bl am_fdw_crumbv`, the value in x15):
  - inside `fb_clean_lines`: entry; every 1,024 lines the line address `p` before the hook and the stride read after it; exit;
  - inside the hook's callees: the producer's entry and exit; every DMA, PWM and UART register access with its address before and its value after (`dma_produce`'s `PWM_STA`; the port's `CS`, `CONBLK_AD`, `TXFR_LEN`; the polled drain's `PWM_STA`/`PWM_FIF1`); the chain's cache cleans; the append; the fallback (`chain_fail`); `kbd_input_poll`'s entry and exit; `uart0_getc_nb`'s `FR` and `DR`.
- A 128-entry ring and a 64-entry table.
- Core 3 changes:
  - it triggers on the machine field (under (i) core 0 keeps recording);
  - it dumps `.data`'s neighbourhood and the lines of `g_wait_hook` and `g_wait_hook_ctx`, through pointers `am_fb_rpi4_fc_start` writes;
  - it prints the crumb count at the dump's start and end;
  - last, it runs labelled probes of `PWM_STA` (0xFE20C804) and the DMA channel's `CS`, `CONBLK_AD` and `TXFR_LEN`. The channel is taken from the CS address core 0 last read and accepted only as 0xFE007000 + 0x100·n, n ≤ 10. Each label is put on the wire, with a `dsb sy`, before its read.

**The addresses, checked against the code and the existing sources, not guessed:**
- `PWM_STA`: `am_audio_rpi4.c`'s `PWM_BASE` (PERIPHERAL_BASE 0xFE000000 + 0x20C800, PWM1, the jack's controller) + 0x04.
- The DMA registers: `am_pwm_dma_rpi4.c`'s `ch_reg()` = 0xFE007000 + 0x100·channel + {0x00, 0x04, 0x14}, per the datasheet extract `releases/R0440_Display_DMA_Line_Copy/docs/sources/bcm2711_ch4_dma_controller.txt` (Tables 38, 39, 43/48).
- The channel: **channel 7, DMA-Lite**, in every capture of this card (`logs/r0546_f3_d7_sota.log`: "audio delivery: DMA (mask=0x000037F5 ch=7 DMA-Lite DEBUG.LITE=1)"). That is `pick_channel`'s lowest Lite channel (7-10) in the firmware's mask 0x37F5.

**Its checks, in scratch:**
- D7 still builds byte-identical with the D8 code in the tree (`a31280f7…`; the recorder's constants are spelled so that D7's assembly text is unchanged).
- The scan `check_core3_watch.py --d8` passes C1-C9 (two new rules: C8, the value recorder and its 29 call ids; C9, core 3's one peripheral read, after a `dsb sy`), and its `--selftest` kills 11 mutants (`core3_scan_d8_candidate.out`). D7's scan is unchanged (7 rules, 7 mutants).
- The candidate kernel is `949cfa73…`, built in scratch, not delivered. Everything is in `d8_candidate_vs_4da8513d.patch`.

### 5.2 The layout: fifteen objects move

The candidate's sections sit at D2's addresses. That needed two placements, both D8-only: `fdw_probe` and `fdw_word` go into the gap before the vectors, because `.text.boot` cannot hold D8's additions. The failure-path helpers (`pwm_fifo_restart`, `mmio_quiesce`, `dma_reset_channel`) are bracketed by the FAIL crumb, not labelled per access, because with them that gap overflowed by 192 bytes.

**But its data layout is not D2's** (`layout_d8_candidate_vs_d2.diff`):
- `g_sd_wait_hook` and `g_sd_wait_hook_ctx` move from 0x165150 to 0x165320;
- the thirteen objects after them (`g_kbd_model`, `g_pointing_model`, `g_wraps`, `g_cycle_flag`, `g_begun`, `g_fb_sink`, `g_ks_plog`, `g_audio_sink`, `g_ks_win_pers`/`lines`/`line0`/`per0`, `g_dispatch_index_built`) move down 16 bytes;
- the other 71 data symbols are where D2 has them, `.data`'s 8 bytes included, and so are the neighbourhoods Addendum 2 B3 and Addendum 3 C3 name (`g_clean_stride` first in `.data`, `g_fc_active`, `g_flip_shared`, `g_fb`).

It is the same fifteen-object shift as D5's first build and D7's second form.

### 5.3 Why: LTO's partition 0 is full

GCC's own WPA log (scratch builds with `-save-temps -fdump-ipa-cgraph` at the link, which leave kernel8.img byte-identical; `gate4_diag4_evidence/lto_partition0.out`):

| build | partition 0, estimated insns as written | partition of the original `am_sd_rpi4_set_wait_hook` | data layout |
|---|---|---|---|
| D2 | 11,216 | 0 | D2's |
| D7 | 11,246 | 0 | D2's |
| D9 | 11,205 | 0 | D2's |
| D7 + one crumb (the stride, in the clean) | 11,257 | 1 | 15 objects moved |
| D8 as specified | 11,537 | 1 | 15 objects moved |

**How the layout follows the partition:**
- Every data object of the LTO units is emitted by LTO's partition 0 (main.c's HAL glue); the units built without LTO (`smp_flip_worker_main.c`'s `fw_mbox` and `fw_hist`, for example) emit their own.
- Their order follows the functions that partition takes in. `g_sd_wait_hook`'s place follows `am_sd_rpi4_set_wait_hook` (called once, from main.c's `install_wait_hooks`; symbol order 456).
- The toolchain's parameters (`gcc -Q --help=params`) are `lto-partitions` 128 and `lto-min-partition` 10,000, so the partition target is 10,000 estimated insns.
- GCC's balanced partitioner, as I read `lto-partition.cc`, stops a partition beyond 9/8 of the target (11,250) and unwinds it to its best cut. The table is consistent with that: every partition 0 that keeps the function is at or below 11,250, and every one that loses it was pushed past.
- **Every function D8 instruments has a symbol order below 456** (`uart0_getc_nb` 18 … `kbd_input_poll` 411), so every crumb counts before the cut, and so do its inlined copies.
- **D7 already sits 4 estimated insns from the limit.** Any D8 that is "D7 plus" crumbs in those functions moves the fifteen objects.

**What was tried before concluding** (`d8_variant_search.out`). All meet the brief, and none keeps the layout:
- the site form: two-line asm, `asm inline` (counted as size 1), the id in a register variable, D7's one-instruction stub form;
- the producer's entry value; the polled drain's crumbs on or off; the fixed-address reads with or without their address;
- `noinline` entry points for the hook's callees (10 combinations);
- crumb subsets, down to the stride alone.

Every unit alone moves the objects. **One crumb (KBD_IN) keeps the layout; two do not.**

### 5.4 The options (his decision; none is taken)

- **(A) D8 as specified, with the layout difference of 5.2.** The fifteen objects lie in one 480-byte window [0x165150, 0x165330) that none of the findings implicates. Everything else is D2's, and the candidate is ready (`949cfa73…`). **Against it:** the stop has so far travelled with the layout (Addendum 2 B3, Addendum 3 C3, C5), so a D8 that runs on would not say whether its crumbs or its fifteen objects let it run.
- **(B) D8's core-3 half only, D2's layout.** This means no new core-0 crumb: core 3 triggers on the field, dumps `g_clean_stride`, `g_fc_virt_req`, `g_wait_hook` and `g_wait_hook_ctx`, and runs the labelled probes. **Measured in scratch:** the candidate with every value crumb compiled out keeps D2's layout and section addresses (`d8_variant_search.out`, row `k_none`); it has not been built from a commit. **What it gives:** at the stop, `g_clean_stride`'s value decides (i) directly, and a probe left without a value names a peripheral hung for core 3 too. It does not name core 0's last access inside the producer.
- **(C) After D9's result, only the half that is still needed:**
  - if D9 stops, (i) is the leading mechanism and (B)'s stride word confirms it;
  - if D9 runs, (ii′) is located, and (A) or (B) narrows it to an access.

  D9 alone already separates (i) from (ii′) (Addendum 3 C6).

## 6. The deviations, and what is judged

- **Outside ADR-0084's numbers by design**, as D1-D7 were: D9 carries D2's `H_guard` (12,000 µs) and phi (0), not annotation A-1's, and A-1 stays suspended since the firmware changed (`docs/gate4_sd_restart.md` section 4).
- **D9's machine code differs from D2's beyond the one call site:**
  - the changed function's own frame;
  - four 68000 handlers' register allocation, an LTO side effect precedented in D6 and D7;
  - code addresses after the change.

  Its data layout is D2's (3.3).
- **D8 is not delivered.** As specified it cannot keep D2's layout, and the layout is the requirement (section 5). It is reported, not worked around; the options are 5.4.
- **The run sheet carries D9 alone.** The brief's D8 boot (`r0546_g2_d8_sota.log`) waits for the D8 decision; the sheet says so to Francesco in one paragraph.
- **Nothing is judged on D9:** whether it reaches t = 120 s, and what the music does at a stop, only locate the defect. What follows is Francesco's decision.
- **`AMINDS_FLIP_DIAG` stays in the tree until that decision**, OFF everywhere; its removal or retention is settled at the freeze together with the declared patch's re-cut (D8.5).

## 7. The host verify

**The host `verify` on a clean clone of `4da8513d`** (`git clone --no-hardlinks`, detached, status clean; `cmake -B build-verify -S . -DCMAKE_BUILD_TYPE=Release && cmake --build build-verify -j3 --target verify`, `TMPDIR` in the scratch directory; `gate4_diag4_evidence/verify_4da8513d_summary.out`):
- **exit 0, `=== RESULT: ALL CHECKS PASSED ===`, in one run**;
- 47,110 lines and 32,264 `[PASS]` lines, the same counts as the last round's run at `acc0cd23`;
- the 20 lines that print `[FAIL]` are the mutant runners' quoted expected failures, the same 20 as `acc0cd23`'s once the numbers are normalised.

The host test of the driver (`test_fb_flip_core.c`, which compiles `am_fb_rpi4.c`) is among them.

**Run by name, outside `verify`**, because `am_fb_rpi4_fc_publish_closing` gained lines (under the D9 define only), against the clean clone's host build:
- T-CUT (`t_cut_4da8513d.out`): 14 PASS, every expectation holds;
- its mutants (`t_cut_mutants_4da8513d.out`): all 6 killed.

## 8. The run sheet

`docs/run_sheet_diag4.md`, in Italian, for Francesco:
- **The card as it is:** the 6 October firmware (2026-09-14 build), `config.txt` from `main`, no `armstub*.bin`, the copy of *State of the Art*.
- **One boot, D9** (`d2aedf4c…`), capture **`r0546_g1_d9_sota.log`**, to t = 120 or the stop. At a stop he notes the t, and whether the music went silent at the same moment as the picture froze or a little after.
- **The questions:** the stop and its t, the picture and the music (around t = 75 in particular), the firmware.
- **Nothing is judged.** The sheet says in one paragraph why D8 is not in it and that the choice is his.
