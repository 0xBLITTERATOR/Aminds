# R0550 + R0551 integration (branch `r0550-r0551-int`, 2026-11-03; Model in force: Sonnet 5.5)

Worktree `/home/francesco/projects/r0550-r0551-int-wt`, from `r0551-gate0` (`34c6026e`), `git merge --no-ff r0550-gate0` (`0ddbdfbe`). Not pushed, not merged to `main`. Scratch `/home/francesco/aminds-build/r0550-r0551-int/`.

## Merge and re-cuts

- **Conflicts: none.** The two overlaps Gate 3 named (`CMakeLists.txt`, `tests/check_smp_barrier.sh`) merged automatically (separate hunks: R0550 moved `R0541_CCO_PIN`, R0551 the `R0549_PINS` table).
- **Re-cut pins: none were needed, each checked:**
  - `tests/check_smp_barrier.sh` B1-B19 on the merged tree: 19 rules, 0 failed (B11, B12 included; the two tables are independent).
  - R0550's `R0550_DECLARED` frozen-view patch (`releases/R0550_Presented_Area/tests/host/declared/src__hal__rpi4__main.c.patch`) and its sha256 pin in `tests/r0542_frozen_view.py`: unchanged. R0551 does not touch `src/hal/rpi4/main.c`; the patch is a diff of `main.c` against the base and is intact. (Gate 3's note that `main.c` is touched by both was wrong for R0551: it touches `src/machine/am_denise.c`, `include/aminds/am_denise.h` and the Reference.)
  - CS7 / RB4 / RB5 / CS1-CS10 and the structure checks: pass inside the whole `verify` below; every `tests/check_*.sh` run bare on the merged tree passes (the four that need an argument were not run bare).
- The only new files are the image recipe, the table, the joint run sheet and this note's evidence.

## Verification (clean clone detached at `c0d7b4ca`, `cmake -DCMAKE_BUILD_TYPE=Release`, `cmake --build -j3 --target verify`)

- **`VERIFY_EXIT=0`**, 23:01 to 23:59 (58 min); 32,982 `[PASS]` lines in 47,994; the 54 `[FAIL]` strings are mutant runners' and guards' quoted expected failures. R0536's host tests T1-T12 and structural check B1-B19 ran inside it; R0550's T-GEOM..P11 and "R0550 mutants: ALL KILLED, M0 PASSES"; R0551's `test_scroll_delayed_load` and "plus 4 correction(s)".
- **T-WAKE-LAT passed**: real p50 84 ns, p90 334 ns, threshold 550 ns (the ordering variants fail as designed). `uptime` before 23:01:45 load 0,86; nothing else was running.
- **Cores Oracle at epsilon = 0** on the same clone: 31 `[PASS]`, 0 `[FAIL]`, exit 5, 9 min 50 s: `VERDICT PASS` frames and audio on *State of the Art* (12,800), *Capricorn One* (12,000), *Workbench 1.3* (6,000); serial and cores SAME; F lines equal `golden/`; `/KBRST` SAME. Exit 5 is the known `rcm` host-timing finding only (0.44-11.6 ms against the 100 us rule; the schedules are identical).
- Gate 4's `disk_io_diff` and `swap_diff` were read on R0551's tree (exit 0); the merge changes neither.

## The integrated images (`tests/target/build_r0550_r0551_int_images.sh`, `tests/target/int_images.txt`)

Name `r0551-bench-i` (13 characters). Machine diff against `827c2318` over `src/machine include reference third_party tools golden`: exactly R0551's seven machine files and two golden files (R0550 declares none); HAL diff over `src/hal`: exactly R0550's four declared files (R0551 declares none); configure witness, banner, boot-line literals, `check_rpi4_boot_image.sh` 41 PASS each: ALL CHECKS PASS. The kernels are larger than R0549's by 4,664 bytes (R0550 alone +2,568, R0551 alone +4,144: not additive, a layout/LTO effect; no check is affected).
