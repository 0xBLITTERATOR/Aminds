# R0546 *Flip Core*, Gate 4 finding B1-HANG, option A: the three diagnostic kernels

**Model in force:** Opus 5.5 (`claude-opus-5-5`), the model the orchestrating session assigned to this step. `.claude/settings.json` carries no model pin. ADR-0084's Q10 puts Gate 4 on Sonnet and names Fable for a named Gate 3/4 finding, so running this step on Opus is a **recorded deviation** (Concurrent Release Protocol rule 14), as it was for the finding itself. It is not a stalled step.

**Scope:**
- Three diagnostic kernels and their run sheet.
- The board was not touched, and no sitting was simulated.
- No ROM or ADF bytes were copied. The Kickstart ROM was read in place by CMake. The diskette is only a name in the image.
- The scratch work ran in `/home/francesco/projects/r0546-diag-scratch/`, outside every work tree, and is deleted afterwards.

## 1. The decision

The finding (`docs/gate4_finding_b1_hang.md`, section 8) offered options A-F. Francesco answered **"1"** on 2026-10-16. That word is recorded verbatim. It is read as **option A**, the first option on the list: tell the candidates apart first, with diagnostic images, one change at a time.

## 2. The three kernels

Each kernel is the F kernel's code (`14cceab0`; `src/` unchanged through `d2815b68`), and each changes exactly one more thing than the one before. All three are *State of the Art*.

| kernel | name (13 characters, like `r0546-bench-f`) | what it changes against F | everything else |
|---|---|---|---|
| **D1** | `r0546-diag-d1` | `H_guard` 12,000 us (M's value, `AM_FC_CAL_H_GUARD_US`) in place of A-1's 1,000 us | cut 1, phi -4,907 us, mode O2, N 5, n_1 100, `L_late` 10,000 us, m 1,000 us: all as F |
| **D2** | `r0546-diag-d2` | D1, and phi 0 (M's value) in place of A-1's -4,907 us | as D1 |
| **D3** | `r0546-diag-d3` | D2, and the cut off (`-DAMINDS_FLIP_CUT=OFF`, an existing option) | as D2 |

The order of the splits is the finding's: first the leading specific candidate (the health query, freed by `H_guard` = 1 ms), then phi, then the cut. The other two differences between F and M are left as F:
- the mode token (`O2` against `unk`) is text only;
- the cap constants are the same at run time (N = 5 in both).

### The kernels as built

They were built from commit `eb88800e` on branch `r0546-gate3` by `tests/target/build_diag_images.sh`, from a clean clone. The table is also in `tests/target/diag_images_r0546.txt`. The full output is `docs/gate4_diag_evidence/build_diag_images_eb88800e.out`: ALL CHECKS PASS.

| kernel | directory | kernel8.img bytes | kernel8.img sha256 | ELF bytes | ELF sha256 |
|---|---|---|---|---|---|
| D1 | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d1` | 933,052 | `19737315bb3a8d3668c79ccc89523f224d6873d69ce56e42f066305a5cf35e1a` | 1,076,296 | `9aa5f7a056943d99f2e616b00bd8f1a9150ca9cad720e40ec72882b20c34c165` |
| D2 | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d2` | 933,052 | `0201d76bf15fa7881f1d8deebeccf36099b820f0fb5a3cf33ba7408670bf12ab` | 1,076,296 | `45f6277e28eba220c859b6a5ca941588b6bfe2ec5b71a0550ea46a8ae98a7660` |
| D3 | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d3` | 933,076 | `d45a7db8b81e827dcf8951cffedc6bcc7bf7a065e49b451491408e7b585dc81c` | 1,076,192 | `212f09658399bdbd1b82a67abe4eef5d02d9add7a6a3e7fd448430673877864d` |

**The banners:**
- D1: `r0546-diag-d1 [... smp=on smp-cores=on flip-core=on flip-cut=on flip-diag=D1 disk=State of the Art (Spaceballs).adf]`
- D2: the same with `r0546-diag-d2` and `flip-diag=D2`.
- D3: `r0546-diag-d3` and `flip-diag=D2`, without `flip-cut=on`. D3 is D2 with the cut off, so it says `D2`.

**The status line tells them apart too:** `[R0546] flip core: started (nbuf=5 cut=1 phi=-4907 ...)` for D1, `cut=1 phi=0` for D2, `cut=0 phi=0` for D3. `H_guard` is not printed. D1 is told from F by its banner (the name and `flip-diag=D1`).

## 3. The mechanism (the smallest one)

**`src/hal/rpi4/CMakeLists.txt`** gains one research-only input, `AMINDS_FLIP_DIAG`. It is a cache STRING: `OFF` (the default), `D1` or `D2`.
- **No recipe sets it**, the shipped recipe included. With it OFF, the file computes what it computed before; section 4 proves it.
- **The computed default refuses it.** It is the **sixteenth deny term** of the cores default (`AND NOT AMINDS_FLIP_DIAG`). A diagnostic configuration is therefore never the shipped one: its recipes must type `-DAMINDS_SMP_CORES=ON`. Without that, refusal (15) fires (row `computed-default-refuses` below).
- **Refusals (21):** a value other than OFF/D1/D2; D1/D2 without `AMINDS_FLIP_CORE`; D1/D2 with `AMINDS_FLIP_CAL`.
- **The banner token** is ` flip-diag=D1|D2`. A configure line `R0546 flip diag: <D> (a DIAGNOSTIC kernel ...)` is printed only when the input is set, so every existing configure log is unchanged.
- **The definitions** are `AM_CORES_FLIP_DIAG_HG12` (D1, D2) and `AM_CORES_FLIP_DIAG_PHI0` (D2), inside the flip core's block.

**`src/hal/rpi4/smp_flip_ctx.h`:** under those two definitions only, `#undef`/`#define` sets `AM_FC_H_GUARD_US` to `AM_FC_CAL_H_GUARD_US` (12,000) and `AM_FC_PHASE_US` to 0.
- A-1's lines are not touched.
- The worker is not touched: core 0 hands both numbers to core 2 through `ctl` in `fc_start`.
- The `AM_CORES*` prefix means `tests/r0542_frozen_view.py` resolves the new conditionals OFF, like every other flip-core conditional.

**Frozen checks amended where they live (annotated):**
- R0546's declared CMake patch (`tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch`) is re-cut against `62c53946`. Its pin in `tests/r0542_frozen_view.py` moves from `8f351d3e...` to `077afb1e...`, with the old value recorded.
- `tests/check_cores_default.sh` CD1 now reads sixteen terms. CD7 finds the new input among the condition's terms.

**New checks in this release's `tests/`:**
- `tests/target/build_diag_images.sh`, the recipe:
  - the machine diff is empty;
  - the `src/hal` files changed are all on the declared list;
  - per kernel: the configure witnesses, the banner tokens present and absent, the name, `disk=`, `-Wall -Wextra -Werror`, `tools/check_rpi4_boot_image.sh`, `tests/check_flip_worker.sh` F1-F10 with `--selftest` (25 mutants), `tests/check_den_worker.sh` kind C (W9, 9 rules) with `--selftest` (18 mutants), and `tests/check_cores_board_structure.sh` (10 rules) with `--selftest` (16 mutants);
  - **a differential read-back of the numbers core 2 is handed**, taken from the linked ELF. F's disassembly materialises no `0x2ee0` (12,000). It holds `0x132b` (4,907, `put_signed`'s magnitude) and `0xecd5` (the upper half of -4,907 packed into `fc_start`'s 64-bit store of `ctl`). Results:
    - D1: `0x2ee0` once; `0x132b` twice and `0xecd5` once.
    - D2 and D3: `0x2ee0` once; `0x132b` and `0xecd5` absent.
    - So a kernel that did not carry its override would fail on the PC, not on the board.
- `tests/host/check_diag_options.sh`: 9 configure rows (`docs/gate4_diag_evidence/check_diag_options.out`, DIAG OPTIONS OK):
  - the three recipes are accepted;
  - OFF typed on the shipped recipe gives the shipped configuration;
  - the F recipe is unchanged;
  - the computed default refuses a diagnostic kernel;
  - the three refusals (21) fire.

## 4. The identity proofs

- **The OFF identity** (`tests/host/off_identity.sh eb88800e`, `docs/gate4_diag_evidence/off_identity_eb88800e.out`): **OFF IDENTITY OK, 17 rows.**
  - Every image built from `eb88800e` with the flip options off is cmp-identical to the base `62c53946`, kernel8.img and ELF.
  - That includes the shipped image (`ks`, 919,784 bytes, `13fb0bde...`), the bench variants, H, W, K, and the `pin` row's pre-existing C4 defect (kernel8.img alone, as before).
- **The F images unchanged** (`build_flip_images.sh` with `ARMS="cal F G"` at `eb88800e` into a scratch directory, `docs/gate4_diag_evidence/build_flip_images_calFG_eb88800e.out`: ALL CHECKS PASS).
  - The rows for F on *State of the Art*, *Capricorn One* and *Workbench 1.3*, G and cal are **byte for byte the rows of the committed table** `tests/target/bench_images_r0546.txt` (built from `14cceab0`): the same kernel8.img and ELF sizes and sha256.
  - For example, F *State of the Art* is `3ad0408d...`, 933,076 bytes.
  - The kernels Francesco sat at (b) are therefore still what `eb88800e` builds. The build directories referenced by run sheet (b) were not overwritten.
- **The host `verify`** on a clean clone of `eb88800e`: see section 6.

## 5. The deviation, and what is judged

**These overrides are outside ADR-0084's numbers by design.** Annotation A-1 sets `H_guard` = 1 ms and phi = -4,907 us by D11's rules. D1 and D2 replace them, as a **diagnosis of a stop**, not as a correction:
- A-1's own rule says a number changed after a capture of sitting (b) exists is a finding, not an edit. These kernels are that finding's instrument. They do not change A-1.
- No ADR text changes for a research image (the finding, section 8, option A).

**Nothing is judged on these kernels.**
- No D12.4 row applies to them, and no outcome of the release is read from them.
- Whether D1, D2 or D3 reaches `t=260` only says which of the three changes, if any, is linked to the stop at `t=75`.
- What follows (options B-F, or the product's numbers) is Francesco's decision.

**`AMINDS_FLIP_DIAG` stays in the tree until that decision.** It is OFF everywhere, and its removal or retention is to be settled at the freeze together with the declared patch's re-cut (D8.5).

## 6. Host `verify` on a clean clone of `eb88800e`

The command was `cmake -B build-verify -S . -DCMAKE_BUILD_TYPE=Release && cmake --build build-verify -j3 --target verify`, with `TMPDIR` in the scratch directory.

The summary is `docs/gate4_diag_evidence/verify_eb88800e_summary.out`.

- **Run 1: exit 2**, at R0541's T-WAKE-LAT, a host timing test. The real protocol's p90 was 583 ns against the 550 ns threshold. `verify` stops at the first failing command, so the commands after it did not run.
  - Run alone three times right after, on the same build, the test gave p90 459, 417 and 375 ns, with 0 failures each time.
  - It is a timing measurement of the host. `src/machine` is not changed, and the change under test is HAL CMake and a HAL header only.
  - **Recorded, not hidden.**
- **Run 2: exit 0** (the same build, the whole target again). `=== RESULT: ALL CHECKS PASSED ===`.
  - 46,313 lines, of which 32,264 are `[PASS]` lines. Part B's run at `14cceab0` also had 32,264.
  - The 20 lines that print `[FAIL]` are the mutant runners' quoted expected failures. They are the same 20 as part B's (`gate3_part_b_evidence/b3_verify_14cceab0_summary.out`), differing only in measured numbers.
  - Every check this step amends passed: `check_cores_default.sh` CD1-CD7 (sixteen terms) and R0543's `mutate_default_flip.sh`. So did the frozen checks that read `src/hal/rpi4/CMakeLists.txt`: `check_cores_options.sh`, `check_smp_release.sh`, `check_smp_barrier.sh`, `check_smp_flip.sh`, `check_component_observation.sh` and `check_interlace_gating.sh`.

## 7. The run sheet

`docs/run_sheet_diag.md` is written in Italian for Francesco. It covers:
- D1 first. If D1 reaches `t=260`, the sitting is complete.
- D2 only if D1 freezes, and D3 only if D2 freezes.
- A freeze is noted with its `t`, and the next kernel goes ahead. Only a capture or kernel error stops the sitting.
- No photographs, nothing judged.
- The questions at the end: did the picture and the music freeze, at which `t`, and is the firmware the same.
