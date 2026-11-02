# R0550 Gate 3 - implementation notes (2026-11-02)

**Model in force: Sonnet 5.5** (`claude-sonnet-5-5`), Gate 0's decision for every Gate of R0550 (the session's commit trailer names Opus 5.5 by the session's
standing instruction; the work was configured and run on Sonnet). Branch `r0550-gate0`, worktree `/home/francesco/projects/r0550-wt`. Base of the
release: `da528858` (main at the branch point; R0549's freeze). Nothing was pushed or merged.

## 1. What was done, in the order of the task

| step | result | commit |
|---|---|---|
| 1. A3 applied to `docs/adr/` | ADR-0058: header Status and Amends, in-place annotations at D1 (3), D3 (4), D4 (3), D6.1, D6.2, D6.5, D6.6, D6.8, D7 (2), Alternative (D), Consequences, Future implications, and Amendment A3 appended whole (RATIFIED 2026-11-02, his words verbatim; the "open" markers of the draft replaced by his answers D1 a, D4 a). Annotations in ADR-0044 D5, ADR-0052 D2/A1.1/A1.2/A1.6, ADR-0072 A1.D3, ADR-0081 D8.3 (unchanged, noted), ADR-0082 D1.3 (the reproduction promise, which the task and A3.7 call D3), ADR-0084 (annotation A-3 with the two inserted rows of D3.8's table, D4.1, D8.5, D16, the Consequences sentence). `CLAUDE.md` NOT edited. | `1fcceeae` |
| 2. Tests first | written and run (section 3) | `40135f29` |
| 3. Implementation | `src/hal/rpi4/am_fb_rpi4.h`, `am_fb_rpi4.c`, `main.c`, annotation in `flip_cal.c` (section 2) | `40135f29`, `a27933b6`, `d6c1ffd4` |
| 4. Mutants | MA1-MA23 (section 4) | `40135f29` |
| 5. Wiring | `CMakeLists.txt`: nine `add_test` and the `verify` commands | `40135f29` |
| 6. verify | section 5 | |
| 7. Oracle | section 6 | |
| 8. Images, identity | section 7 | `68febce1`, `a27933b6`, `ab03c037` |
| frozen checks amended where they live | section 8 | `40135f29`, `bc50709d` |

## 2. The change (files, lines; `git diff da528858 HEAD -- src`: 4 files, +360 / -40)

- `src/hal/rpi4/am_fb_rpi4.h` (+104): `AM_FB_RPI4_PRES_BORDER_LORES` (8, with the node006F quotation and "decided, not sourced: A3.3"),
  `_MARGIN_PERIODS`, `_FIRST_PERIOD`, `_PERIODS`, `REQ_WIDTH` (now the rectangle's), `REQ_WIDTH_STD`, `WIDE_ROWS` (flip images: `NREQ * H` = 3,072, D4 (a)); the
  fields `margin_periods`, `geom_fallback`, `geom_wide_w`, `geom_wide_virt_h`, `geom_wide_nbuf`; the helpers `am_fb_rpi4_margin` (clamped),
  `_pres_first`, `_pres_cols`, `_copy_first`, `_copy_periods`; declarations of `am_fb_rpi4_margin_for_width`, `_req_width`, `_request_next`, `_geom_print`.
- `src/hal/rpi4/am_fb_rpi4.c` (+231/-): the four pure functions; `g_req_wide`; `put_config_tags` takes both width words from `am_fb_rpi4_req_width(g_req_wide)`;
  `am_fb_rpi4_init`: the clears and the reset of `g_req_wide`/`g_fc_virt_req` at the top, the refusal leg through `request_next` (first cause kept), the zero-readback
  default `am_fb_rpi4_req_width(g_req_wide)` (C3), the margin from the GRANTED width, the UNDERGRANT leg after `fc_nbuf` and before the boot clear (the wide
  grant's digits saved first, the diagnostic words cleared, at most one more request); `fb_on_line`: `first`/`cols` once per line, `colour[x + first]`, the
  fill loops to `cols`.
- `src/hal/rpi4/main.c` (+64/-): the two replicas by the same helpers (four statements each), the static asserts (the specification's three plus a fifth that
  names the standard window's two constants, see deviation 4), the copy call through `am_fb_rpi4_copy_first/_periods`, the boot line through
  `am_fb_rpi4_geom_print(&g_fb, uart0_puts, put_dec32)` (`put_dec32` is new, Kickstart images only), two comment re-derivations.
- `src/hal/rpi4/flip_cal.c`: one annotation line (comment only).
- Nothing in `src/machine`, `include/`, `reference/`, `golden/`, `tools/` changed (`git diff da528858 HEAD -- src/machine include reference third_party tools golden` is empty).

Every constant traces to A3: 8 lores (node006F), x2 (a lores pixel is two periods, `am_chipset.h`), the standard window's four constants, 4 x 227 (`AM_TIMING_LINE_CCK_SHORT`)
for the machine's line, 3,072 = `NREQ * H` (D4 (a)), 1,024 = `2 * H` (ADR-0084 D3.8 row 1). No literal 242, 666, 672, 913 or 914 is written anywhere in `src` or `include`.

## 3. Tests (new, in `releases/R0550_Presented_Area/tests/host/`)

| file | covers | cases (PASS) |
|---|---|---|
| `test_presented_area.c`, `run_presented_area_tests.sh` | T-GEOM, T-WIDE, T-STD, T-LACE, T-SHORT, T-GRANTW, T-LADDER, T-FLIP5W, T-BOOT; built std, flip, flip with `WIDE_ROWS` = 2,560 (D4 (b)) | 136 over the three builds |
| `test_init_ladder.c`, `run_init_tests.sh`, `fake_fw.h` | T-INIT I1-I10 against the real `am_fb_rpi4_init` through the mailbox seam; same three builds | 35 |
| `test_replicas.c`, `run_replica_test.sh` | T-REPLICA (extraction asserted: C9) | 14 |
| `test_hash_unchanged.c`, `run_hash_test.sh` | T-HASH (real `board_hash.c`) | 1 |
| `test_copy_range_refusal.c`, `run_copy_range.sh` | T-COPY: the log refuses 242 + 672, accepts 242 + 670 and 258 + 640; chains of the delivered rows equal with and without the (242, 670) window on the three titles (3,000 fields each) | 4 + 3 |
| `geom_lines.c`, `run_grammar_check.sh` | T-GRAM: the real function's 7 lines (+ one with extra fields) in a real capture, five old checkers, original and flip twin | 8 |
| `check_presented_area.py/.sh` | P1-P11; `--selftest` runs them on the real tree and on one scratch mutant each | 11 + 11 killed |
| `mutate_presented_area.sh` | M0 and MA1-MA23 (MA23 in two forms) | 24 killed, M0 passes |

**The red run.** The implementation was drafted before the tests were written (a departure from "tests first", recorded here, not hidden). The tests were then run against
an export of the UNCHANGED tree (`git archive 3cfa1ec0 src include`, `R0550_SRC`/`R0550_INC`): both runners FAIL AT COMPILE TIME as expected
(`AM_FB_RPI4_PRES_*` undeclared, `margin_periods`, `geom_fallback`, `am_fb_rpi4_geom_print` unknown). That is the only red a new API can give; the mutants are the
evidence that each assertion bites.

**Findings that changed the tests, not the ratified behaviour:**
1. A hand-built struct cannot show a wrong column: the colour table `g_xrgb_lut` is a static of the driver filled only by `am_fb_rpi4_init`. `test_presented_area.c` therefore runs
   ONE init through the fake firmware to fill it (the specification said it "reaches no mailbox call"). Every struct is still hand-built.
2. T-WIDE's "line 300 written" cannot be seen with a 512-row buffer: the short-grant guard (`top + 1 >= height`) refuses the row anyway, so MA16 survived the first time. The case now
   draws lines 43, 300 and 301 into a 600-row buffer; MA16 dies.
3. A first `MA23` form (a fourth request allowed) could loop for ever; the runner has a 60 s timeout per runner, a hang counts as a kill. MA23 is run in two forms (`MA23`, `MA23b`).

## 4. Mutants

`bash releases/R0550_Presented_Area/tests/host/mutate_presented_area.sh`: M0 (no edit) passes PA INIT REP HASH PCHK; **MA1-MA23 all killed** (MA23 and MA23b: 25 runs, 24 kills + M0).
MA1-MA8, MA11-MA13, MA15, MA16, MA19, MA23, MA23b by `test_presented_area` (PA); MA14, MA17, MA18, MA20, MA21 by `test_init_ladder` (INIT; MA14, MA17, MA18, MA21 also by P7, P11, P10, P9);
MA9, MA10 by `test_replicas` (REP); MA22 by P8 (and INIT). MA6 is the RATIFIED ALTERNATIVE of D1 (b): had Francesco answered (b), M0 and MA6 would swap roles; he answered (a).

## 5. verify

Run in two parts on the same clean clone (`git clone --no-hardlinks` of this worktree under `/home/francesco/aminds-build/r0550-gate3/verify/src`, `cmake -S . -B build-verify -DCMAKE_BUILD_TYPE=Release`, `-j3`):
the first `cmake --build build-verify -j3 --target verify` stopped at the first failing command (`check_smp_barrier.sh` B11, B12: the finding of section 8); after the fix the remaining 170 commands were run one by
one, continuing past a failure (`runrest.sh`): **one** more failure, `R0543 mutate_default_flip.sh` (its scratch copy lacked R0550's declared directory), fixed in `53d0b2de` and re-run: **76 mutants, 76 killed**. Everything else passed, including
every R0550 command (T-GEOM..T-BOOT, T-INIT, T-REPLICA, T-HASH, T-COPY, T-GRAM, P1-P11 and the selftest, MA1-MA23), `check_display_window_spelling.sh`, `check_component_observation.sh`, R0488's, R0461's and R0546's tests, `check_flip_mbox.sh`,
`check_board_hash.sh`, `check_interlace_gating.sh`, R0542's `mutate_bf.sh`, R0546's interlace-gating mutants.
**T-WAKE-LAT** (`test_cores_wake_lat`, p90 threshold 550 ns) returned 0 in the run with another agent on the host; its reading: **p90 333 ns, p50 84 ns** on an idle host (a run of the binary by itself, after the Oracle) and PASS in the two `verify` runs; it never failed, so nothing is owed to Gate 4 on it beyond the usual re-read.
**The final `verify` run** (clone at `b5815e31`, 55 min 22 s, `-j3`, the host otherwise quiet): the target ran command 1 to 613 with no failure (the whole of the earlier part, R0535-R0549, the mutation runners of R0541/R0542/R0543/R0546, then R0550's own commands up to and including `run_replica_test.sh`); command 614 (the echo line of the next R0550 command) died in the target's `/bin/sh`:
**"Unterminated quoted string"** - my own echo text had an apostrophe ("Oracle's"). Fixed in `b4312be6` (`CMakeLists.txt` only; `src` untouched), the build tree regenerated, and the **last 51 commands of the target (R0550's remaining commands, then everything after them) run one by one with `sh -c`, as make runs them: 51 of 51 pass** (R0550 T-HASH, T-COPY, T-GRAM, P1-P11, selftest, MA1-MA23, then R0461's, R0488's, R0463's... to `check_move_matrix_derivation.py`). I did not repeat the 55 minutes for an echo string; the target as a whole therefore has not been seen to finish in one piece at the last commit. **Gate 4 runs it once, whole.**
**Summary of failures met and fixed in verify (none was a defect of the ratified behaviour):** (1) `check_smp_barrier.sh` B11/B12 (section 8); (2) `mutate_default_flip.sh` scratch copy lacked R0550's declared directory (and the three older mutation runners got the same one-token fix); (3) the apostrophe.

## 6. The Oracle

`releases/R0541_Denise_Core1/tests/host/oracle_cores.sh <build-verify> <work>` (the shipped machine, serial and cores schedules, against the Frozen Reference, three titles at full length, ROM and diskettes read in place):
**31 `[PASS]`, 0 `[FAIL]`, exit 5**; the oracle frames and audio of the cores run against the Reference are `VERDICT PASS` at epsilon = 0 on *State of the Art* (12,800 fields exact, 14,164,800 samples),
*Capricorn One* (12,000; 13,282,107) and *Workbench 1.3* (6,000; 6,639,750); barriers identical (3,993,600 on the first); the F lines equal `golden/` line by line. Exit 5 is "everything holds but an rcm finding" as at R0546 and R0549: the worker's largest per-replay
host CPU time was 3.04 ms (first run of the first title) and 0.66 ms (the second) against the 100 us reading rule, **on a host shared with another agent**; it is a host measure and the schedules are identical (as R0549's Gate 4 read it).
The machine did not change (`git diff da528858 53d0b2de -- src/machine include reference third_party tools golden` is empty and the 13 machine objects of the board build are code-and-data-identical), so this proves the build, not a behaviour. The 3,200-field export `cmp` of specification 4.3 was not run separately (same reason); say so if Gate 4 wants it.

## 7. Images and identity

Built by `tests/target/build_r0550_images.sh 53d0b2de /home/francesco/aminds-build/r0550-gate3/images` (a clean clone outside every work tree, fresh named build directories, ROM read in place; all checks PASS:
configure witness `R0546 flip: ON, cut: ON, cal: OFF` and `R0542 cores: ON`, the banner name and `disk=`, the boot-line literals present in the image (`grep -a`), `tools/check_rpi4_boot_image.sh` 41 PASS on each,
the machine diff against `da528858` EMPTY, and the control `kernel8-r0549-shipped.img` sha256 `2390fd8dd626...` as recorded). Source of the images: commit `53d0b2de`; every later commit of this release changes documents only
(`git diff 53d0b2de HEAD -- src include reference tools` is empty - checked at the last commit). **They are NOT in the delivery directory**; the session places them when the sitting is drawn.

| arm | image name | diskette | kernel8.img bytes | kernel8.img sha256 |
|---|---|---|---|---|
| P | `r0550-bench-p` | State of the Art (Spaceballs).adf | 935644 | `812b220c8c4d3c3b0ff1e46fbc46fe337f58a426b14377e693f404466d056860` |
| P | `r0550-bench-p` | Capricorn One (Cydonia).adf | 935628 | `1500ce55bf0f87f23abcf875ca84f7281768bf1348dee88d182f03e3f80087e3` |
| P | `r0550-bench-p` | Wb13_1.adf | 935596 | `d37fe07b89ee9b58e0fcc300a7af19e178cd5ff1f9a7b4387db4aa376a5d3345` |

Files: `/home/francesco/aminds-build/r0550-gate3/images/build-r0550-p-{sota,capricorn,wb13}/kernel8.img` and `aminds_rpi4_boot.elf`; the table with the elf hashes is `images/r0550_images.txt`.
(The images first built at `68febce1` were superseded by the struct-placement and `g_req_wide` changes and are not the ones listed.)

**Identity (specification 6)**, `tests/target/identity_objects.sh da528858 53d0b2de <dir> [--h]`, run for the default Kickstart image (`r0550-bench-p`, State of the Art) and for R0544's H options (`r0544-bench-h`, Capricorn One):
all 13 objects of `src/machine` code-and-data-identical, and every other object but two (`am_fb_rpi4`, `main`) identical; the functions that differ are the declared ones
(`fb_on_line`, `am_fb_rpi4_init`, `am_fb_rpi4_request_next`, `_margin_for_width`, `_req_width`, `_geom_print` with its inlined `gp_*`, `put_dec32`, and `kernel_main` where it calls the new print) plus, class "layout shift" (they differ only in immediates because `am_fb_rpi4_t`
grew by 24 bytes and `.bss` moved): `am_fb_rpi4_fc_publish_closing`, `am_fb_rpi4_flip` (P image only), `fc_field`, `fc_status`, `ks_field`, `ks_on_start`, `ks_on_status`, `ks_sd_error`, `ks_storage_load` (+ `ks_boundary`, `ks_drain`, `vs_poll.part.0` in H).
`board_hash.o` and every `smp_den_*` object are identical in the H image (the board Oracle's half cannot move; T-HASH proves it by test). `efficient_on_line` / `lut_on_line` are not compiled in a Kickstart image.
The method and its limit are deviation 8. One function outside the declared list did stop Gate 3 once (`put_dec32`, a helper this release added; declared) and, in the H image, `am_fb_rpi4_flip` (scheduling noise caused by a new initialised static; `g_req_wide` was made zero-initialised and the function became identical).


## 8. Older assertions amended where they live (specification 3), with dispositions

| file | disposition |
|---|---|
| `tests/check_display_window_spelling.sh` | checks (1)-(4) kept as written; added (1b) the four `AM_FB_RPI4_PRES_*` defined once, in `am_fb_rpi4.h`; (2b) node006F attached; (3b) no literal 242/672/913/914/666 (comment-blind, definitions excluded by name); (4b) the sinks name the helpers; (5b) nothing outside `src/hal/rpi4` names `AM_FB_RPI4_PRES_*`. Its mutants are P1, P2, P3 of `check_presented_area.py --selftest`. |
| `tests/check_component_observation.sh` R17 (e) (2)-(3) | (2): last two arguments are `am_fb_rpi4_copy_first(&g_fb)`, `am_fb_rpi4_copy_periods(&g_fb)`; (3): `colour[` is exactly `x + first` twice in `fb_on_line`, which defines `first` from `am_fb_rpi4_pres_first(`; the `row17_declared` key text for the H/W skip updated to match. Passes in every view. |
| `releases/R0532_Window_Copy/tests/host/mutate_window_check.sh` P39 | re-pointed to `line->colour[x + first]` -> `[x + 241u]` (7 of 7 mutants killed; its P43 needs an image argument and was not run). |
| `tests/check_smp_barrier.sh` B11, B12 | **not in the specification's list; found by verify.** B11 demands that `main.c` less its gated blocks equal R0536's base; R0550's `main.c` edits are not under an `AM_CORES*` conditional, so mechanism (1) of the frozen view cannot undo them. A FIFTH LAYER was added the way R0543/R0546 added theirs: `releases/R0550_Presented_Area/tests/host/declared/src__hal__rpi4__main.c.patch` (cut against `da528858`, sha256 pinned in `tests/r0542_frozen_view.py` as `R0550_DECLARED`, reverse-applied first with zero fuzz). B12's sha256 pin of `check_component_observation.sh` moved with the file (history kept in the comment). **The patch must be re-cut by any commit that edits `main.c`** (R0551 will, if it touches `main.c`). |
| `tests/check_flip_mbox.sh`, `check_board_hash.sh` (12), `check_interlace_gating.sh` | run: unchanged (PASS). |
| R0461 `test_display_window.c`, R0488 `test_interlace_presentation.c`, R0546 `test_fb_flip_core.c`, `test_publish_nohook.c`, R0532 `measure_di_assumptions.c`, `flip_cal.c` | one comment annotation each; no assertion changed (margin 0 is the fallback's state). |
| R0542 `test_bf_e2e.c`, `mutate_bf.sh` E3; R0546 `mutate_interlace_gating_r0546.sh`, `check_publish_clean.sh` | in `verify` (section 5). |
| the DISABLED identity scripts | not re-run (A3.6, D2 (a)). |

## 9. Deviations and things the specification got wrong or left open

1. **Tests were written after the implementation** (section 3); the red run is a compile failure.
2. **`test_presented_area.c` makes one init through the fake firmware** (finding 1 above).
3. **The boot line prints numbers as plain decimals** built from the constants (`3072-row`, `1024 rows`, `virt_h=2438`), not with the thousands comma the specification's prose shows
   (`3,072-row ... 1,024 rows`). Reason: the existing check (3) of `check_display_window_spelling.sh` bans the literals 258, 897 and 640 in `src` string literals too (it only strips comments),
   and the specification's own line text contains all three; building the line from the constants is the only way to keep that ratified check as it is and the rule "the numbers are spelled once". The prefix `[R0550] presented area: ` and
   every word are the specification's; the reading script (not written, see 11) must use these digits.
4. **A fifth `_Static_assert` in `main.c`** naming `AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD` and `_PERIODS` (the rectangle is the standard window widened by the margin). The specification
   says check (4) of the spelling script "is kept as written because the sinks still name the four constants"; `main.c` no longer did (it reaches them through the helpers), so check (4) failed. The assert is meaningful and keeps the check unedited.
5. **The new `am_fb_rpi4_t` fields are placed LAST in the struct, outside the flip block** (the specification does not say where). Placed after `ready` they shifted the offset of every later field and every function that touches them (the identity row listed ~20 functions); at the end no existing offset moves.
6. **`g_req_wide` is zero-initialised** (set to 1 first thing in every init): an initialised static put a word in `.data` and changed instruction scheduling in `am_fb_rpi4_flip` in the H image.
7. **T-COPY** reuses R0532's `pict_window.c` through scratch copies of R0528's `pict.c` with two substitutions asserted to apply once (`W` 640 -> 672; `margin_periods = 16` after the struct is built), so that the (242, 670) window is exercised at margin 16; 3,000 fields a title rather than full length (the chain equality is per field; full length can be run by passing the count).
8. **Object-level identity** (`identity_objects.sh`): the images are LTO, so `.obj` files hold bytecode and cannot be compared; the method builds both revisions with `-ffat-lto-objects` (and `-Wno-error=stringop-overflow -Wno-error=array-bounds`, which the non-LTO flow trips on in `am_sha256.c`) from ONE directory (no embedded path differs), compares the machine code per function with the encoding word, the absolute offsets and the section-relative addends normalised, and the initialised data sections. A function that differs ONLY in immediates (an offset into a structure or into `.bss`, which moved because `am_fb_rpi4_t` grew by 24 bytes) is classed "layout shift", reported and allowed. **Limit:** that class is blind to an immediate changed for another reason in an undeclared function. The declared list was extended by the functions the compiler really changed (the `gp_*` helpers inlined into `am_fb_rpi4_geom_print`, `am_fb_rpi4_req_width`, `put_dec32`).
9. **MA6** is the ratified alternative of D1 and is killed under D1 (a); **MA23** is run in two forms.
10. **R-PO and bring-up stages**: `am_fb_rpi4_geom_print` is linked into every image that links the driver but called only in the Kickstart stage; it is printed in the H and W images too (the specification says "every Kickstart image").
11. **NOT DONE in this Gate 3 run: `tests/target/presented_area_reading.py` (+ the Perl second reader, `--selftest`, `mutate_presented_reading.sh`) and `tests/target/run_sheet.md`** (specification 8-9: the sitting's reading script and the "Parte P" run sheet). They were not in the task's list and are board-sitting preparation; the sheet needs the kernels' final names and sha256 (section 7) and, if the sitting is joint, R0551's sheet. They are the first work of the next step.
12. The specification's "T-INIT ... I6 (ii) ... a canary shows the sink writes no column beyond 639" is realised with a woven (LACE) line and a pitch of exactly 4 x 640, so a spill lands in the NEXT row, which the test pre-fills.

## 10. Needs Francesco's decision

NOTHING in A3 was changed. Open items for him or for Gate 4/5, none a decision of this Gate:
- the `R0550_DECLARED` patch of `main.c` (a frozen-check mechanism, section 8) is a fifth layer in a chain he ratified for R0542/R0543/R0546; it is the same mechanism and was applied without asking, per the precedent; say so if he wants it otherwise;
- **R0551 merges with R0550**: both will edit `src/hal/rpi4/main.c`/`tests/check_smp_barrier.sh` pins if R0551 touches them; whichever merges second re-cuts the patch and the pin;
- `CLAUDE.md` item 1 sentences to change at Gate 5 (section 11).

## 11. For Gate 5: the `CLAUDE.md` sentences A3 says must change

(Not edited now.) In item 1 of "Start here": (a) the sentence that `AMINDS_FLIP_CORE` and `AMINDS_FLIP_CUT` are ON by default and "`-DAMINDS_FLIP_CORE=OFF` reproduces R0543's image byte for byte" - the promise ends at R0550 (A3.6, D2 (a); ADR-0084 D8.5); (b) "`-DAMINDS_SMP_CORES=OFF` reproduces the pre-flip image" (R0543's sentence, ADR-0082 D3 as annotated); (c) the **Next** list: R0550 is no longer next once frozen (the sentence names R0550 as the first of "R0550, R0551, then the closure audit proposal"), and R-CAPRI-LEFTCOL's "horizontal half" closes only if the sitting reads the "p" whole; (d) the register line that R-KBD-SOTA is "read at the same sitting". Also the Release Document's Gate 3/4/5 rows and the state file's ledger rows (R-CAPRI-LEFTCOL, A3.8's C-PA1, R-PA-VERT, R-PA-TUBE, R-PA-FW, R-PA-720P, R-PA-REGRANT).
