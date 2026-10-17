# R0546 *Flip Core*, Gate 4 finding B1-HANG, option A, second round: the diagnostic kernels D4 (the trace) and D5 (the direct call)

**Model in force:** Opus 5.5 (`claude-opus-5-5`), the model the orchestrating session assigned to this step. `.claude/settings.json` carries no model pin. ADR-0084's Q10 puts Gate 4 on Sonnet and names Fable for a named Gate 3/4 finding, so running this step on Opus is a **recorded deviation** (Concurrent Release Protocol rule 14), as it was for the finding and for the first round. It is not a stalled step.

**Scope:**
- Two more diagnostic kernels, their recipe and checks, and their run sheet (`docs/run_sheet_diag2.md`, in Italian).
- The board was not touched, and no sitting was simulated.
- No ROM or ADF bytes were copied. The Kickstart ROM was read in place by CMake; the diskette is only a name in the image.
- The scratch work ran in `/home/francesco/projects/r0546-diag2-scratch/`, outside every work tree, and is deleted afterwards. Nothing was left running.

## 1. Why a second round

Francesco's option A ("1", 2026-10-16) is a bisection, one change at a time. The first round (`docs/gate4_diag_kernels.md`) and its boots (`docs/gate4_finding_b1_hang.md`, Addendum 1) established:
- every boot with the cut on (F, D1, D2) stops silently between machine t = 75 s and t = 80 s;
- D3, which is D2 with the cut off, ran to t = 265 s;
- no host run reproduces the stop.

Addendum 1 section A5 named the next boots: D4 (a trace that says where core 0 stops) and D5 (`ks_cut` called directly, which tests hypothesis (a), a wild jump through the hook, alone). This round builds exactly those two. D6 (the cut split between `set_field` and `fc0_cut`) is not built: it waits for D4 and D5.

**A hypothesis this round keeps live:** a 32-bit truncation of CNTPCT, or of something derived from it, on the cut-on path. CNTPCT runs at 54 MHz, and 2^32 / 54 MHz = 79.54 s after the counter starts, which is machine t ≈ 78.6 s on these boots: inside the window. Addendum 1 found no 32-bit use of the counter on core 0 and saw M and D3 cross the wrap. This round re-checked the cut-only functions of the D2 ELF (section 6) and makes D4 print the counter whole, high and low words, so that a stop at the wrap is visible on the wire.

## 2. The two kernels

Both are D2's code (cut on, phi 0, `H_guard` 12,000 us, mode O2, N 5, n_1 100, `L_late` 10,000 us, m 1,000 us), *State of the Art*, with one thing added.

| kernel | name (13 characters) | what it adds to D2 | definition |
|---|---|---|---|
| **D4** | `r0546-diag-d4` | the trace of core 0's cut path on the console, from machine field 3,700 to the stop (section 3) | `AM_CORES_FLIP_DIAG_TRACE` |
| **D5** | `r0546-diag-d5` | `fb_on_frame` calls `ks_cut` **directly** (through `am_fc_diag_cut`, with its own context `&g_fb`, the one `fc_start` installs) and **never reads** `fc_cut_hook` or `fc_cut_ctx`. No trace. | `AM_CORES_FLIP_DIAG_DIRECT` |

**The banners:**
- D4: `r0546-diag-d4 [... smp=on smp-cores=on flip-core=on flip-cut=on flip-diag=D4 disk=State of the Art (Spaceballs).adf]`
- D5: the same with `r0546-diag-d5` and `flip-diag=D5`.

Both print `[R0546] flip core: started (nbuf=5 cut=1 phi=0 m=1000)`, as D2 does.

### The kernels as built

They were built from commit `ff610562` on branch `r0546-gate3` by `tests/target/build_diag_images.sh`, from a clean clone, into the work tree's ignored `build-*` directories. The table is also in `tests/target/diag_images_r0546.txt`. The full output is `docs/gate4_diag2_evidence/build_diag_images_ff610562.out`: **ALL CHECKS PASS, 55 PASS lines.**

| kernel | directory | kernel8.img bytes | kernel8.img sha256 | ELF bytes | ELF sha256 |
|---|---|---|---|---|---|
| D4 | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d4` | 933,180 | `2313d574a5da069cfba5d2620a4ef41f45a9a6e165f0ca2f0e825412c9149a0b` | 1,076,672 | `8c7acd873cce386e86be830887f32d1924f12dbbb0b707e55da055c8bf5139d7` |
| D5 | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d5` | 933,052 | `8bc44b9c66ed78374fac44c7762e508de7b16ff78a7eeaf9b83f4bb869e5faa1` | 1,076,336 | `385571eed36f6f02aad7c5f0abcfaf962aa164749ea3d5d830a79988058883e8` |

**D1, D2 and D3 were rebuilt by the same run, and each is byte for byte its row in the table committed from `eb88800e`** (kernel8.img and ELF, sizes and sha256; the script checks this). The kernels Francesco booted in the first round are therefore still what the tree builds, and their directories were overwritten with identical files.

## 3. D4's trace: the line format and the byte budget

### What it prints

From the first marker or governor call at or after machine field 3,700 (`g_machine.timing.frame`, the `frame=` of the status line; field 3,700 is machine t ≈ 73.9 s), on core 0's own console, until the stop. **Every print is flushed** (`uart0_tx_flush`: the transmit ring empty, every byte in the PL011's 32-byte FIFO) before core 0 goes on. The FIFO empties on its own, so a stop after a print cannot lose it.

| where | what is printed | meaning of each character |
|---|---|---|
| `fb_on_frame`, at the field marker, inside the step's drain | `[R0546 TR] m` … `k` … `K` … `M\n` | `m`: the hook words are read and about to be called through; `k`: `ks_cut` entered (after its `g_fc_active` guard); `K`: `ks_cut` about to return (after `set_field` and `fc0_cut`); `M`: the call through the hook returned |
| `gov_present_gated`'s cut branch, in `ks_field` after the step | `[R0546 TR] g` … `p` … `P` … `G\n` | `g`: the branch entered; `p`: `am_fb_rpi4_fc_publish_closing` about to run; `P`: it returned; `fc_field` runs between `P` and `G`; `G`: the branch about to return |
| the full line | `[R0546 TR] <w> f=<field> c=<CNTPCT high>:<low> h=<fc_cut_hook> x=<fc_cut_ctx> n=<nclosing> hd=<head> b=<back high>:<low> d=<d>` | `w` = `S` at the first traced field; `F` at the governor's entry on every field whose number ends in 0 (before `g`); `H` at the marker, before the call, **whenever the hook or its context differs from the values recorded at `S`**, printed with the values about to be used. Hex: CNTPCT, the two pointers and `back` (`tail`:`busy`); decimal: the field, `nclosing`, `head`, `d`. |

An example of a full line (the values are illustrative):

```
[R0546 TR] F f=3710 c=00000000:FFFFFFFF h=0000000000083A80 x=00000000001642E0 n=1 hd=3660 b=00000E4A:00000013 d=2
```

The tag `[R0546 TR]` is new. Every line is complete and newline-terminated in the normal flow, so the status lines still start at the beginning of a line and `tests/check_flip_log_grammar.sh` (which reads only its anchored lines) is not disturbed. One exception is known and harmless: a `WARNING` printed once by `fc_field` would land between `P` and `G` on the same line.

### The byte budget

At 115,200 baud 8N1 the wire carries 11,520 bytes a second (86.8 us a byte). PAL gives 50.08 fields a second (3,756 fields at t = 75 s).

| item | bytes | how often | bytes a second |
|---|---|---|---|
| marker line `[R0546 TR] mkKM\n` | 16 | every field | 801 |
| governor line `[R0546 TR] gpPG\n` | 16 | every field | 801 |
| full line (`F`) | 114 (with 4-digit field and head) | every tenth field | 571 |
| **trace total** | **43.4 a field** | | **2,173 (18.9 % of the wire)** |
| the status line (measured: 1,014-1,015 bytes in `r0546_d2_sota.log`) | about 1,015 | every 5 s | 203 |
| **all** | | | **2,376 (20.6 %)** |

**The 4 KB TX ring.** The trace never leaves bytes in the ring, because each print is flushed. The ring's fill therefore stays at what it was without the trace (at most the status line, about 1,015 bytes, under 4,096), and `uart0_tx_stalls` stays 0.

**What the flushes cost core 0.**
- A 16-byte line fits in the FIFO. It waits only if the FIFO still holds bytes from before: at most about 1.4 ms.
- The full line waits for about 82 bytes to leave the wire: about 7 ms, once every tenth field. It is printed at the governor's entry, before the governor's own real-time wait, so the slack of that wait absorbs it.
- **The first trace print after each status line waits for the status line to leave the wire: up to about 85 ms, once every 5 s.** This is the pre-R0483 behaviour of every print, accepted here because the stop could fall just after a status line. During every wait the UART's TX-wait hook feeds the audio FIFO (R0453), but the machine does not run, so a short click of the music or a short hitch of the picture after each status line from t ≈ 74 s on is expected. The run sheet tells Francesco so.

**Why not a full line every field.** That is 146 bytes a field, 7,300 bytes a second (63 % of the wire), and with the flushes about 10 ms of waiting in each 20 ms field. The bus process would fall below real time on the path under test, and the audio would starve. Single-character markers every field, the full line every tenth field, and **the full line at once whenever the hook words change** keep the per-field location exact and the load under a fifth of the wire.

### How the last bytes are read (after the boot)

| the last trace bytes on the wire | where core 0 stopped |
|---|---|
| `[R0546 TR] m`, nothing after | between the read of the hook words and `ks_cut`'s first print: **the call through the pointer went elsewhere** (hypothesis (a)), or `ks_cut` hung before its print |
| `…mk` | inside `set_field` or `fc0_cut` (the cut proper) |
| `…mkK` | on the return from `ks_cut`, or in the trace's exit |
| `…mkKM` and its newline, then nothing | after the marker, in the rest of the step (the drain, the machine), before the governor |
| `[R0546 TR] g`, or `…gp` | `…gp`: inside `am_fb_rpi4_fc_publish_closing` (the clean of the closing buffers, its wait hook, the publication) |
| `…gpP` | inside `fc_field` (the watch, the seqlock read) |
| `…gpPG` and its newline, then nothing | outside the traced regions: the rest of `ks_field`, the governor's wait, the loop |
| an `H` line | the hook words **changed**: (a) shown, with the values core 0 was about to branch to |
| no trace line at all after the `S` line, while the status lines also stop | the console itself, or the whole ARM complex |

The `c=` values tell whether the stop follows the counter's low word wrapping (`00000000:FFFF…` then `00000001:…`). The `S` line comes before the t = 75 status line (field 3,700 < 3,756).

## 4. The mechanism (the smallest one, the first round's)

**`src/hal/rpi4/CMakeLists.txt`:** the research-only input `AMINDS_FLIP_DIAG` gains the values **D4** and **D5**.
- It is still `OFF` by default, still set by no recipe, the shipped one included, and still the **sixteenth deny term** of the cores default: a diagnostic recipe must type `-DAMINDS_SMP_CORES=ON`.
- **Refusals (21):** the value test admits `OFF|D1|D2|D4|D5`, and a new row refuses **D4 or D5 without `AMINDS_FLIP_CUT=ON`** (both are about the cut at the marker). The other two rows stand: no diagnostic value without the flip core, none with the calibration image.
- **Definitions:** D4 and D5 define `AM_CORES_FLIP_DIAG_HG12` and `AM_CORES_FLIP_DIAG_PHI0` (D2's numbers, through `smp_flip_ctx.h` as before). D4 also defines `AM_CORES_FLIP_DIAG_TRACE`, and D5 also defines `AM_CORES_FLIP_DIAG_DIRECT`.
- The banner token is ` flip-diag=D4|D5`, and the configure line `R0546 flip diag: <D> …` appears only when the input is set.

**`src/hal/rpi4/main.c`:**
- Under `AM_CORES_FLIP_DIAG_TRACE`: the trace (`fc_tr_*`, `am_fc_diag_tr_hook_in/out`, after `fc_field`), the markers in the governor's cut branch, and `k`/`K` in `ks_cut`. They are placed so that every text the frozen checks and mutants match stays contiguous (`if (!g_fc_active) return;` followed by the `fb` line; the `lace`/`lof`/`set_field` block; the gate). The counter is read in `main.c`, so `am_fb_rpi4.c` still holds exactly one `mrs %0, cntpct_el0`, the one T-CUT substitutes.
- Under `AM_CORES_FLIP_DIAG_DIRECT`: `am_fc_diag_cut(ctx)`, a `noinline` entry that calls `ks_cut`. It is placed after `ks_cut`, outside the text `check_interlace_gating.sh` extracts.

**`src/hal/rpi4/am_fb_rpi4.c` / `.h`:**
- Inside `fb_on_frame`'s existing `#ifdef AM_CORES_FLIP_CUT` block, D5 calls `am_fc_diag_cut(fb)` when `fb` is non-NULL and never reads the hook words.
- D4 reads the two words once, calls `am_fc_diag_tr_hook_in`, calls through them, then calls `am_fc_diag_tr_hook_out`.
- Otherwise the block is the old call, unchanged. The prototypes are under the same macros.

**`src/hal/rpi4/smp_flip_ctx.h`:** one comment names D4 and D5.

**All new code is under `AM_CORES_FLIP_DIAG_*` macros.** `tests/r0542_frozen_view.py` therefore resolves it OFF. So does `check_component_observation.sh`: its views 0, 1 and C treat every `AM_CORES_FLIP*` macro as undefined, and its F view defines only `AM_CORES`, `AM_CORES_FLIP` and `AM_CORES_FLIP_CUT`.

**Why `noinline`** (commit `ff610562`, on top of `19f91fb5`).
- The first D5 build let LTO inline `ks_cut` into `fb_on_frame`, and with it the `.bss` order moved: `g_pres_log` from 0x168000 to 0x409d00, and `g_disk_medium` from 0x254030 to 0x168000. That is a confound for a test meant to change only the call.
- With `am_fc_diag_cut` `noinline`, `fb_on_frame` ends in a direct `b am_fc_diag_cut`, and the large objects are back at D2's addresses (section 5).
- D4's two entry points are `noinline` for the same reason. `fb_on_frame` keeps D2's shape: the hook word loaded, a call to the trace, the call through the register, the trace.

**Frozen checks amended where they live (annotated):** R0546's declared CMake patch (`tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch`, exactly `git diff 62c53946 -- src/hal/rpi4/CMakeLists.txt`) is re-cut, and its pin in `tests/r0542_frozen_view.py` moves from `077afb1e...` to `71910e4f0f78f0e4f6bcc75a5179649ee018d960ed867a6dda56fedaa2168c1a`, with the old value recorded.

**Checks extended in this release's `tests/`:**
- **`tests/target/build_diag_images.sh`** builds D1-D5. Per kernel, everything the first round checked, unchanged:
  - the machine diff, empty;
  - the declared `src/hal` list;
  - the configure witnesses;
  - the banner tokens present and absent, the name and `disk=`;
  - `-Wall -Wextra -Werror`;
  - `tools/check_rpi4_boot_image.sh`;
  - `check_flip_worker.sh` F1-F10 and `--selftest` (25 mutants);
  - **W9**, `check_den_worker.sh` kind C (9 rules), and `--selftest` (18 mutants);
  - `check_cores_board_structure.sh` (10 rules) and `--selftest` (16 mutants);
  - the differential read-back of the numbers core 2 is handed (D4 and D5: `0x2ee0` once, and `0x132b`/`0xecd5` absent, as in D2).

  Two checks are new:
  - **The trace and the call, read back from each linked ELF.**
    - D4: `[R0546 TR]` in the image, and `fb_on_frame` loading the hook word (+208) and branching through a register.
    - D5: no `[R0546 TR]`, and `fb_on_frame` with no load of the hook word and no register branch.
    - D1-D3: no `[R0546 TR]`.
    - Measured: D1 and D2 have 1 load and 1 register branch (D2's tail call `br x16`); D3 has 0 and 0; D4 has 1 and 1 (`blr x2`); D5 has 0 and 0.
  - **D1-D3 against the committed table:** each row equals the row built from `eb88800e`.
- **`tests/host/check_diag_options.sh`**, 13 configure rows (`docs/gate4_diag2_evidence/check_diag_options.out`, DIAG OPTIONS OK):
  - the four recipes D1-D3 (as before), D4 and D5 accepted;
  - OFF typed on the shipped recipe gives the shipped configuration;
  - the F recipe unchanged;
  - the computed default refuses a diagnostic kernel;
  - refusals (21): the value (D3 is still not a value), no flip core, the calibration image, D4 without the cut, D5 without the cut.

## 5. The layout of D4 and D5 against D2 (a caveat for reading the boots)

The stop has no known mechanism. A memory corruption whose victim depends on where objects sit is one of the open classes (Addendum 1 A5 (a), (b)). So the data layout of each diagnostic kernel was compared with D2's (`docs/gate4_diag2_evidence/layout_d2_d4_d5.out`, from `nm`).

| kernel | `g_pres_log` | `g_disk_medium` | `g_fb` | `g_flip_shared` | `g_machine` | `g_uart0_tx_head` | data/bss objects that moved against D2 |
|---|---|---|---|---|---|---|---|
| D1, D2, D3, F | 0x168000 | 0x254030 | 0x164310 | 0x164a80 | 0x529f80 | 0x164000 | (D1, D3 and F: none of these) |
| **D5** | 0x168000 | 0x254030 | 0x164310 | 0x164a80 | 0x529f80 | 0x164000 | **15 small objects**, each by 16 bytes or less, in 0x1651xx-0x1653xx: `g_sd_wait_hook` / `_ctx` moved behind the others (the input models, the sinks, the window words) |
| **D4** | 0x168000 | 0x254030 | **0x1642e0** (-48) | **0x164a00** (-128, M's address) | 0x529f80 | **0x1649d4** | 57 objects: the UART's, the mailbox's and the flip core's small statics, and `g_fb` |

**D5 is as clean a test of the call as LTO allows.** `g_fb`, the hook words' home, its neighbours, the flip cells, the presentation log and the machine sit where they sit in D2. Only a block of small unrelated statics moves.

**D4 perturbs both layout and timing.** The trace adds statics and inlines the UART's ring code. So:
- **if D4 stops, its last bytes locate the stop**;
- **if D4 runs past t = 80 s, nothing is cleared.** The stop would then be sensitive to timing or layout, which is itself a finding to bring to Francesco.

## 6. The 32-bit counter hypothesis: what the code shows

The cut-only functions of the D2 ELF (`build-r0546-diag-d2`, identical at `ff610562`) were read for counter use:
- `fb_on_frame` (12 instructions), `ks_cut` (92) and `fc_field` (232) read no counter.
- `am_fb_rpi4_fc_publish_closing.constprop.0` reads `cntpct_el0` once into `x7` and stores it with a 64-bit `str x7` into `slot_t`. `slot_t` is `uint64_t`, written by `fc0_publish`. The same function runs in D3 (through `fc_cut_publish`), which ran past the wrap.
- `hal_wait_cb`, the wait hook the clean and the UART call, reads no counter itself; it is shared with D3.

No 32-bit truncation is on the cut-only path as compiled. This is consistent with Addendum 1 A3, and it does not exclude a truncation in code that only the cut's timing reaches. D4 prints the whole counter at every tenth field and at the start, so a stop at the wrap would show `c=00000000:FFFF…` as the last full line.

## 7. The identity proofs

- **The OFF identity** (`tests/host/off_identity.sh ff610562`, `docs/gate4_diag2_evidence/off_identity_ff610562.out`): **OFF IDENTITY OK, 17 rows.** Every image built from `ff610562` with the flip options off is cmp-identical to the base `62c53946`, kernel8.img and ELF:
  - the shipped image (`ks`, 919,784 bytes, `13fb0bde...`);
  - the bench variants, H, W and K;
  - the `pin` row's pre-existing C4 defect (kernel8.img alone, as before).

  Every recipe that does not set `AMINDS_FLIP_DIAG` is byte-identical.
- **The F images unchanged** (`build_flip_images.sh` with `ARMS="cal F G"` at `ff610562` into a scratch directory, `docs/gate4_diag2_evidence/build_flip_images_calFG_ff610562.out`): **ALL CHECKS PASS.** The rows for cal, for F on *State of the Art*, *Capricorn One* and *Workbench 1.3*, and for G are byte for byte the rows of the committed table `tests/target/bench_images_r0546.txt`, built from `14cceab0`. The comparison is in `docs/gate4_diag2_evidence/flip_images_vs_committed_ff610562.out`: kernel8.img and ELF, sizes and sha256. For example, F *State of the Art* is `3ad0408d...`, 933,076 bytes. The build directories referenced by the earlier run sheets were not touched.
- **D1-D3 unchanged:** section 2. Their rows are byte for byte those of `eb88800e`.
- **`-Werror`:** D4 and D5 (and D1-D3) built under `-Wall -Wextra -Werror`; the build script checks the flags.
- **The host `verify` on a clean clone of `ff610562`** (`git clone --no-hardlinks`, detached, status clean; `cmake -B build-verify -S . -DCMAKE_BUILD_TYPE=Release && cmake --build build-verify -j3 --target verify`, with `TMPDIR` in the scratch directory; summary in `docs/gate4_diag2_evidence/verify_ff610562_summary.out`): **exit 0, `=== RESULT: ALL CHECKS PASSED ===`, in one run.**
  - The log has 47,109 lines, of which 32,264 are `[PASS]` lines, the same count as part B's run at `14cceab0` and the first round's run 2.
  - The 20 lines that print `[FAIL]` are the mutant runners' quoted expected failures, the same 20 as part B's once the numbers are normalised.
  - R0541's T-WAKE-LAT passed this time (real p90 333 ns).
  - Among the checks that read the files this step edits: `check_cores_default.sh` CD1-CD7, `check_interlace_gating.sh`, `check_smp_flip.sh`, `check_smp_release.sh`, `check_flip_mbox.sh`, and `check_component_observation.sh` with its F view.
- **T-CUT, which `verify` does not run**, was run by name against the clean clone's host library, because `ks_cut` and `fb_on_frame` gained lines. It extracts `ks_cut` and substitutes `am_fb_rpi4.c`'s one counter read. The results are in `docs/gate4_diag2_evidence/t_cut_ff610562.out`, every expectation holds (14 PASS), and in `t_cut_mutants_ff610562.out`, all 6 mutants killed. So are `mutate_interlace_gating_r0546.sh` and `check_flip_mbox.sh --selftest`, run by name before the first commit: every mutant killed.

## 8. The deviation, and what is judged

**These kernels are outside ADR-0084's numbers by design**, as D1-D3 were. They carry D2's `H_guard` and phi, not annotation A-1's. D4 also adds console output that D7.4 does not allow in a product image, and D5 replaces D6.1's "hook installed in the driver" with a direct call. All of this is **a diagnosis of a stop**, not a correction:
- A-1's own rule says a number changed after a capture of sitting (b) exists is a finding, not an edit. These kernels are that finding's instruments.
- No ADR text changes for a research image (the finding, section 8, option A).

**Nothing is judged on these kernels.**
- No D12.4 row applies, and no outcome of the release is read from them.
- D4 only says where core 0 stops, if it stops. D5 only says whether the call through the pointer is necessary for the stop.
- What follows is Francesco's decision: D6, a fix, keeping the cut off, or the options of section 8.

**`AMINDS_FLIP_DIAG` stays in the tree until that decision**, OFF everywhere. Its removal or retention is to be settled at the freeze together with the declared patch's re-cut (D8.5).

## 9. The run sheet

`docs/run_sheet_diag2.md` is written in Italian for Francesco. It covers:
- the SD card as it is now: the new card, the 6 October firmware, `config.txt` from `main`, no `armstub*.bin`;
- **D4 first**, on *State of the Art*, until it stops or reaches `t=100`, captured as `logs/r0546_d4_sota.log`;
- **then D5, in every case**, until `t=260` or the stop, captured as `logs/r0546_d5_sota.log`;
- a stop is recorded with its `t`, with a 30-second wait (so that D4's last bytes arrive) before power-off;
- D4's trace lines and the expected small hitch after each status line;
- the questions: the `t` of each stop, the picture and the music for each kernel, and whether the card is unchanged.

No photographs, nothing judged.
