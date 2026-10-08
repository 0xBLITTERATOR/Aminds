# R0532 - Gate 3 implementation notes

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`). Gate 3, 2026-10-08. Base: `2324abd3` (ADR-0072 Amendment A1 ratified; `src` identical to `2e6f0aac`, R0531 Gate 3). Nothing committed. Build dirs: `build-r0532` (host), `build-r0532-rpi4` (`r0532-hash`, `AMINDS_BOARD_HASH=ON`, `joy.adf`), `build-r0532-bench-rpi4` (`r0532-bench`, `AMINDS_BOARD_HASH=OFF`, `State of the Art (Spaceballs).adf`); options copied from `build-r0528-*`'s CMakeCache. Logs: `logs/r0532_*`.

## What was changed

| file | change |
|---|---|
| `include/aminds/am_present.h` | `win_line0, win_lines, win_per0, win_pers` (uint16_t) at the end of `am_present_log_t`; the WHO WRITES WHAT paragraph and the contract sentence (spec 1.1, 1.4). `sizeof(am_present_log_t)` 962,600 -> **962,608**, `sizeof(am_machine_t)` **1,486,008** unchanged (compiler, this tree). |
| `include/aminds/am_bus.h`, `am_machine.h`, `am_display_sink.h` | `am_bus_present_window`, `am_machine_present_window` declarations; the sink contract sentence. |
| `src/machine/am_bus.c` | `am_bus_present_window` (spec 1.2, in the specified order, nothing changed on a refusal); `bus_pres_push_row`'s copy is the windowed form of spec 1.3 (row always appended; header-only outside the declared lines). |
| `src/machine/am_machine.c` | `am_machine_present_window` (NULL -> INVALID_ARGUMENT, not composed -> NOT_INITIALIZED). |
| `src/hal/rpi4/guest.c/.h`, `main.c` | `guest_set_present_window`; `guest_run_kickstart` declares the window right after `am_machine_present_start` and fails the stage (code 4) as that call does; `main.c` calls it once with the four `AM_CHIPSET_PAL_STD_WINDOW_*` identifiers (44, 256, 258, 640: re-read in `am_chipset.h:1398-1401`, and `fb_on_line` reads exactly those: `am_fb_rpi4.c:633-638`, `:682`, `:701`) after two `_Static_assert`s (258+640 <= 912, 44+256 <= 313); `main.c` includes `aminds/am_chipset.h`. |
| `src/hal/rpi4/freestanding.c` | `memcpy` is the tiered, alignment-respecting form of spec 1.6, verbatim; the false R0526-era comment is replaced. |
| `tools/check_rpi4_boot_image.sh` | the family pattern `name(\.[A-Za-z0-9_.]+)?` in the `nm` definition and undefined greps and in the awk header and `bl` search (the dot spelled `[.]` inside awk). "Inlined away" is reported only when no symbol of the family exists. |
| `tests/check_component_observation.sh` | R17 writers (the four words -> `am_bus_present_window`, and the vacuity guard), `draining`'s okd list, R18's `okm` list (`am_machine_present_window`); **R17 (e)** (1)-(4) and **R19** (1)-(3) as sub-functions `r17e`, `r19`; row (17)'s PASS text. R18 is unchanged: still 40 reads, 20 paths. |
| `CMakeLists.txt` | `test_window_copy` (ctest `window_copy`), ctest `freestanding_memcpy` and both in `verify`. |

## Tests and mutants (`releases/R0532_Window_Copy/tests/host/`)

`test_window_copy.c` (T-WIN, 47,655 checks, 0 failed; includes `am_bus.c` textually through `AM_BUS_C_PATH`, overridable for the mutants), `test_freestanding_memcpy.c` + `run_memcpy.sh` (T-MEMCPY, `freestanding.c` itself renamed; variants host, `-fsanitize=alignment`, the board's cross-compiler with the board's flags and LTO sections stripped, and the same with `-mstrict-align`), `pict_window.c` + `pict_window_run.sh` (T-PICT-W: R0528's `pict.c` by inclusion, never appended to; the window declared; every slot poisoned `0xA5A5`), `mutate_window_check.sh`, `mutate_window_code.sh`, `image_sweep.sh`.

## Results (all on the working tree at base `2324abd3` plus this change)

- **T-PICT-W** (`logs/r0532_pict_window_gate3.log`): *State of the Art* 12,800 flips `4be2baf2c4716c47`, *Capricorn One* 11,265 `864df0cdceb7dd1d`, *Workbench 1.3* 6,000 `94c8e9d2640d11e7`; **0 differing flips, 0 differing rows** on all three; markers = fields_closed, 0 hooks without a marker, `inline_drains` 0. HEAD is the base tree (`2324abd3`, built by R0528's `build_tree.sh`).
- **T-DIFF** (R0528's `diff_titles.sh`, called): three titles at full length, manifest, rows, raw audio, barrier file with groups: **byte-identical**; the base's F lines equal the golden's. Case (c) (R0522's `t7b_script.txt`): byte-identical.
- **T-WIN** 47,655 checks 0 failed; **T-MEMCPY** 23,552 cases, 0 failures in all four variants (`logs/r0532_*` and the ctest `freestanding_memcpy`, host + sanitizer).
- **Code mutants** (`logs/r0532_mutate_window_code_run1_pict.log`, `..._run2.log`): W1-W4 differ on every title (12,800/11,265/6,000; 11,701/7,805/5,474; 11,918/9,634/5,485; 12,800/11,265/6,000 differing flips: the same figures as Gate 1's M2 for W2, W3); W5-W11 (W10 as a-d) all killed by T-WIN (W8 by a crash: the wrapped length overruns, the test segfaults); M-1, M-2, M-3, M-6 killed (M-1 and M-6 only by the sanitizer, as the specification says), M-4 and M-8 pass as declared equivalents; W12, M-5, M-7 declared. The first run's M-2 anchor matched two places (`memset` has the same loop head), fixed to include the `am_u64` store and rerun.
- **Check mutants** (`logs/r0532_mutate_window_check.log`): P36-P41 and P44 killed with row (17) and the named rule; **P43** a and b killed on the real image through wrapper `nm`/`objdump` (a defined `memcpy.isra.0` that calls itself: `[FAIL] memcpy contains a call to memcpy`; an undefined one: `[FAIL] memcpy is UNDEFINED`); PN1-PN4, PN5a, PN5b as required. **The old patterns pass P43a** (verified: HEAD's script on the same wrapper prints `memcpy inlined away` and `memcpy does not call itself`), which is the defect C2 found. P42 stays withdrawn.
- **Boot check** `tools/check_rpi4_boot_image.sh`: **40 PASS, 0 FAIL** on `r0532-hash` and on `r0532-bench` (`logs/r0532_bootcheck_*.log`) with the extended patterns; in both images `memcpy` is the out-of-line clone `memcpy.isra.0` (0x3ac bytes, **0 `bl` instructions inside**).
- **Image sweep** (`logs/r0532_image_sweep.log`, `image_sweep.sh`): on `r0532-bench` ten call sites: `kernel_main` 2, `am_storage_writeback` 2, `am_storage_load.part.0` 2, `am_bus_deliver_rows.part.0` 1 (the log), **`am_denise_replay.isra.0` 3**. `mmu_enable` is inlined in `kernel_main` (`msr sctlr_el1` at `0x8b6c0`); the two `kernel_main` calls are at `0x8b918` and `0x8bd74`, **after it; no `memcpy` call precedes `mmu_enable`** (on `r0532-hash`: `guest_run_kickstart.constprop.0` 1 and `kernel_main` 1, also after). The tiered form does not need that; it is recorded.
- Images: `r0532-hash` `kernel8.img` 912,080 bytes, sha256 `675de808...`; `r0532-bench` 892,212 bytes (`r0528-bench` 891,420: **+792 bytes**), sha256 `46a81f09...`.
- Earlier runners: R0524 component, R0525 disk observation (with the bench ELF given as an absolute path), R0526 record, R0527 back-edge, R0528 presentation check: all pass (`logs/r0532_earlier_*`).
- `verify` and ctest: see the end of this file.

## Finding for the sitting and the coordinator (not a defect of the specification, a fact it said Gate 3 would measure)

**In the new image Denise's three row copies (`am_denise_replay.isra.0`) and the log's copy are all calls to `memcpy.isra.0`.** Spec 1.7 and A1 Context 5 said the r0528 image had inline 16-byte `ldp`/`stp` loops for Denise's copies and that a general `memcpy` would not touch them. With the tiered `memcpy` defined in the same LTO unit the compiler no longer inlines them; they now run the tiered code (the 16-byte-aligned `ldp`/`stp` path of M10 when both pointers are 16-aligned, else the 8-byte or 4-byte tier). That is the "generic calls replace specialised inline copies" risk A1 named for storage (M7), now seen in the hottest caller after the log. Whether it is slower than the inline loops cannot be known on the host (a VM, not an A72); **`r0532-bench` against `r0528-bench` at the sitting decides it** (A1's R-PRES-COPY closing text), and `am_denise_replay`'s three destination/source alignments should be read from the disassembly if the ratio disappoints. I did not change anything for this (Smallest Correct Change; the form is ratified).

## Deviations from the specification

1. `mutate_window_check.sh` counts P43 as two runs (a, b): 9 runs in all.
2. `docs/check_citations.py` (Gate 1's checker) asserts `git diff --stat src include tools tests` against Gate 1's tree is empty; it cannot pass after Gate 3 by construction. Not run. Gate 4 item 4 (its exit 0 after the final text) is Gate 4's.
3. Spec 5 T-WIN (b) "source pointer offset by 0..3 words": done as `srcbuf + off`; (c) restricts to the first 500 rows (< 512, so that every row has a fresh poisoned slot; a reused slot legitimately holds the earlier row, which is the contract).
4. Not run at Gate 3: the Oracle (`acceptance.sh`), R0528's `timeit.sh` host cost, `r0532-wb`: Gate 4 items. The code-mutant runners of R0524 (input halves), R0525 (disk io), R0526/R0527/R0528 code runners that need extra built trees were not rerun; the check-mutation runners were.

## verify and ctest

- `make -C build-r0532 verify` (`logs/r0532_verify.log`): completes, `[FAIL]` count **0**, `[PASS]` count **31,211**, including T-WIN (47,655 checks, 0 failed) and the T-MEMCPY run (host and alignment sanitizer). The first two attempts stopped on a `/bin/sh` syntax error in my own `echo` lines in `CMakeLists.txt` (an apostrophe, then parentheses, which CMake does not escape); fixed and rerun.
- `ctest -j4` (`logs/r0532_ctest.log`): 221 of 223 passed; `disk_io_diff` (450.9 s) and `swap_diff` (423.4 s) failed **while running in parallel with other tests**; each rerun **alone passes** (254 s and 286 s). The cause of the parallel failures was not investigated (a time limit under load is the likely reason, not established); both touch no file of this change.
