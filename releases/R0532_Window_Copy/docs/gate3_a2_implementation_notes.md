# R0532 - Gate 3 implementation notes, ADR-0072 Amendment A2 (revision 7, ratified 2026-10-08)

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; the Gate Model Policy default; no escalation). Gate 3 of the remedy, 2026-10-08. Authority: `specs/window_copy_r3.md` (revision 7, Q5b applied), `docs/adr_0072_a2.md`. Base: `a11081f3` (A2 ratified). Local commits only; nothing pushed, nothing tagged; nothing done on the board. Logs: `logs/r0532g3a2_*` (git-ignored). Build directories (git-ignored, repository root): `build-r0532g3a2-{ctl,bench,hash,ins,host}`; scratch of my own in `build-r0532g3a2-work/`.

## Commits

| commit | message (first words) | what |
|---|---|---|
| `443065d0` (A) | the instrument (A2.D2) alone | `iii.patch` applied as it is (sha256 `ce0d88d6cac2498934b0729a29d18485524983b8fe734952b0108c9016b75e18`, the value spec 5 names): `src/hal/rpi4/am_pmu_rpi4.c/.h`, `guest.c`. HAL only. |
| `16ffce03` (B) | the alignment (A2.D1) | `ii16.patch` applied as it is: `include/aminds/am_denise.h`, `am_present.h`, `am_machine.h`, `src/hal/rpi4/main.c`, `mmu.h`, `tests/machine/test_disk_drive.c`, `tests/check_denise_process_structure.sh`, `releases/R0532_Window_Copy/docs/check_citations.py`; plus the new files under `releases/R0532_Window_Copy/tests/host/`: `tier_check.sh`, `tier_check.py`, `a64.py`, `mutate_row_align.sh`, `mutate_denise_alignas.sh`, `measure_di_assumptions.c`. |
| (C) | this file, `mutate_tier_check.sh`, a comment fix in `test_disk_drive.c` | see Deviations 3 and 4. No `src` or `include` change. |

`git diff --stat 443065d0 16ffce03 -- src include` (K against C): `am_denise.h` 28, `am_machine.h` 4, `am_present.h` 11, `main.c` 4, `mmu.h` 3 lines: **only the D1 headers, the pins and the asserts**, as spec 5 requires. Both patches applied clean on `a11081f3` (the prototypes were written for `445d0968`; `src` is identical).

## What changed, per file

| file | change (spec 1) |
|---|---|
| `am_denise.h` | `_Alignas(16)` on `colour`, `code`, `spr` of `am_den_row_t` and on `den_line`, `den_code`, `den_spr` of `am_denise_t`, each with the R-ROW-ALIGN comment; the asserts: `offsetof(...) % 16` for the six members; `sizeof(am_den_row_t) % 16` and the three line buffers' half-stride `% 16`; `_Alignof(am_den_row_t)`, `_Alignof(am_denise_t)` `% 16`. |
| `am_present.h` | `_Alignas(16)` on `am_pres_row_t.colour`; asserts `offsetof(colour) % 16`, `sizeof(am_pres_row_t) % 16`, `_Alignof(am_pres_row_t)`, `_Alignof(am_present_log_t)` `% 16`. |
| `am_machine.h` | `_Alignof(am_machine_t) % 16 == 0`. |
| `main.c`, `mmu.h`, `test_disk_drive.c` | the pins at 1,486,032 with their texts: `main.c:220` `_Static_assert(... == 1486032u` ("was 1,486,008") and an R0532 paragraph in the history comment above it; `mmu.h` "1,486,032 bytes since R0532 ... it was 1,486,008 bytes since R0528"; `test_disk_drive.c` both `CHECK`s, **the failure message "sizeof(am_machine_t) is 1,486,032"** (the verify log prints it on the PASS line: `logs/r0532g3a2_verify.log:40297`), the history string and the second comment. |
| `check_denise_process_structure.sh` | rule (5)(9): `_Alignas(...)` stripped before a member is read, and a declaration that yields no member name is a FAILURE. Check (5)(9) reports **53 fields** under D1 (HEAD 53; the old parser under D1 gives 50). |
| `check_citations.py` | the layout sweep accepts `[32, 1856, 16, 3680, 966704, 1486032, 544, 1840]` on a tree whose `am_present.h` carries `_Alignas(16)`. |
| `am_pmu_rpi4.c/.h`, `guest.c` | D2 as in spec 1.2: `am_pmu_rpi4_snapshot`, `am_pmu_rpi4_wraps`; `begin()` at the top of the stage; the baseline snapshot after `mark_t = timer_now();` and in the rewind guard after its three baselines; `am_pmu_rpi4_poll();` first in the `AM_LINE_WATCH_LINE` block; the ` pmu:` field (or ` pmu=void`) before `on_status`. |
| `tests/host/tier_check.sh`, `tier_check.py`, `a64.py` | the tier check (spec 2.3), written from `analyse.py` and `a64.py`. Gate mode requires: coverage (every destination byte written once, every source byte read) on all 16 runs; Denise's three copies' destination and source 0 mod 16 in all 12 runs; at most 600 / 320 / 320 instructions (Denise colour/code/spr) and 1,000 (log), worst case over the four parities. `--measure` applies no threshold (for C). Exit codes: 0 pass, 1 threshold/alignment, 3 call sites not three and one, 4 coverage, 5 interpreter refused an instruction form. |
| `tests/host/mutate_row_align.sh`, `mutate_denise_alignas.sh` | the prototypes promoted, logic unchanged (only the "PROTOTYPE" header line replaced). |
| `tests/host/mutate_tier_check.sh` | new: builds A-1, A-1b, A-2, A-3d, A-3 on real images and requires the tier check to fail on each (and to pass on the control with the same assert/pin stripping). |
| `tests/host/measure_di_assumptions.c` | new: m-d (spec 2.6). |

## Results

**Host.**
- `cmake --build build-r0532g3a2-host --target verify -j4` (`logs/r0532g3a2_verify.log`): completes (rc 0, 7 min 54 s), **[PASS] 31,211, [FAIL] 0** (the counts of the previous Gate 4 run and of the prototype run). Includes T-WIN (47,655 checks, 0 failed), T-MEMCPY, the structure check ((5)(9) over 53 fields), `check_component_observation.sh`, `check_kbd_reset.sh`, `test_disk_drive`.
- `ctest -j4` (`logs/r0532g3a2_ctest.log`): **223 of 223 passed** in 595.6 s; the two long diff tests passed in parallel this time (`disk_io_diff` 546.6 s, `swap_diff` 564.1 s; R-TEST-WS did not bite because nothing else ran).
- **T-PICT-W** (`logs/r0532g3a2_pict_window.log`; base = `git archive 443065d0` built by R0528's `build_tree.sh`, changed = the committed tree): *State of the Art* 12,800 flips `4be2baf2c4716c47`, *Capricorn One* 11,265 `864df0cdceb7dd1d`, *Workbench 1.3* 6,000 `94c8e9d2640d11e7`; **0 differing flips, 0 differing rows**; markers = fields_closed on all three, 0 hooks without a marker, `inline_drains` 0.
- **T-DIFF** (`diff_titles.sh`, `logs/r0532g3a2_tdiff.log`): three titles at full length, manifest, rows, audio, barrier file with groups: **byte-identical**; the base exporter's F lines equal the golden's (12,800 / 12,000 / 6,000). Case (c) (R0522's `t7b_script.txt`, `logs/r0532g3a2_tdiff_casec.log`): byte-identical.
- **Oracle** (`releases/R0517_Line_Loop/tests/host/acceptance.sh`, `logs/r0532g3a2_acceptance.log`, 2 min 59 s), epsilon = 0: *State of the Art* F-LINES PASS 12,800, fields exact 12,800 admitted 0 failed 0, rows differing 0, VERDICT PASS, BARRIERS PASS at 3,993,600; *Capricorn One* 12,000 exact 12,000, BARRIERS 3,744,735; *Workbench 1.3* 6,000 exact 6,000, BARRIERS 1,872,000; all VERDICT PASS.
- `tests/check_reference_frozen.sh`: rc 0, "reference/ equals commit 8aa205e5 plus 2 correction(s) ... (30 listed files)". `git diff a11081f3 HEAD -- reference` is empty.
- All `tests/check_*.sh` (25) were run on the tree after commit A (no `[FAIL]`); on B they run inside `verify`.

**m-d, the two `dI_s` assumptions, MEASURED** (`measure_di_assumptions.c`, `logs/r0532g3a2_measure_di.log`; the host machine on *State of the Art*, 12,800 fields, presentation log and the board's window declared, as T-PICT-W runs it): `rows_produced` = **3,993,600 = 12,800 x 312** (difference 0), `rows_dropped` 0, the sink received exactly 312 lines between the field markers in **12,800 of 12,800** fields, no field with LACE set. Window rows (vpos 44 to 299): 3,276,800 (= 12,800 x 256); **minimum `units` 908** over all fields and over the steady state (field >= 3,250); 0 rows below 898. Both assumptions hold on the model: `dI_s` = 6,729,448 x `F` stands, no correction. They are now [measured] for the host machine; on the board they remain what Part 3 (the hash) makes equal.

**Tier check** (`logs/r0532g3a2_tier_*.log`), instructions executed by the shipped `memcpy` code for the four copies of one line (memcpy bodies; the call, argument set-up and `ret`, about ten instructions a call, are in neither):

| image | Denise colour / code / spr (worst parity) | log window copy | per line | alignment | gate |
|---|---|---|---|---|---|
| C `r0532-ctl` | 10,967 / 5,495 / 5,495 (mean 21,957 in all) | 1,629 | **23,586** | destinations/sources 8 mod 16 or 6 mod 16 | `--measure`: rc 0; gate mode: **rc 1** (12 alignment misses, all four caps exceeded), as it should on the unaligned control |
| K `r0532-bench` | **486 / 258 / 258** (1,002 in all) | **881** | **1,883** | 12 of 12 runs 0 mod 16; `g_machine` at 0x2750b0 (0 mod 16), `g_pres_log` 0x17d000 | **PASS (rc 0)**: caps 600 / 320 / 320 / 1,000 |
| K-hash `r0532-hash` | 486 / 258 / 258 | 881 | 1,883 | 12 of 12 | PASS (rc 0) |
| R `r0528-ins` | the copies are inline loops: `analyse` finds no `bl` | | | | exit 3 ("call sites not as expected"), as spec 2.3 says: the check does not apply to R |

The static count that §6 assumes: Denise 21,957 -> 1,002 = **20,955** fewer, log 1,629 -> 881 = **748** fewer, whole 21,703 fewer: **identical to the prototypes' figures**; `dI_s` = (20,955 x 312 + 748 x 256) x `F` = 6,729,448 x `F` is confirmed on the committed ELFs. Coverage ok on every run.

**Boot check** `tools/check_rpi4_boot_image.sh` (RPI4_OBJDUMP, RPI4_READELF set to the Arm toolchain's): **40 PASS, 0 FAIL on all four images** (`logs/r0532g3a2_bootcheck_*.log`). **Image sweep** (`image_sweep.sh`, `logs/r0532g3a2_image_sweep_*.log`): in C, K and K-hash `memcpy` is the clone `memcpy.isra.0` with 0 `bl` inside; no `memcpy` call in `kernel_main` precedes `msr sctlr_el1` (C and K: calls at 0x8b8e0 and 0x8be6c after 0x8b680; K-hash: 0x8ed90 after 0x8eb38). **Handler diff** (spec 2.4, recorded not gated): K against C **101** of 1,123 `handle_*`; R against C **106**.

**Mutants** (each log in `logs/r0532g3a2_mutate_*.log`):
- `mutate_row_align.sh`: unmutated no assert fires; A-1, A-1b, A-2, A-3 killed by the asserts; **A-3d killed by `sizeof`/`_Alignof` only** (the `offsetof` asserts do not fire: the review's coincidence reproduced); A-1c declared equivalent. ALL AS EXPECTED.
- `mutate_tier_check.sh` (real images, asserts and pin stripped from the mutant tree, tree from `git archive 16ffce03 -- include src tools third_party`): control passes the tier check; **A-1 killed** (Denise `colour` source 14 mod 16), **A-1b killed** (destination 8 mod 16), **A-2 killed** (log copy 1,629 > 1,000), **A-3d killed** (source 8 mod 16), **A-3 killed**. ALL AS EXPECTED.
- A-4 (stale pin 1,486,008 in `main.c`): the cross build stops at `main.c:220: static assertion failed: "am_machine_t changed size ..."` (`logs/r0532g3a2_mutate_A4.log`); the `test_disk_drive` half is covered by the pin text itself and was not run against a mutated pin (see Deviations).
- A-5 (`snapshot` without the re-read loop): declared not killable on the host, as the spec says.
- `mutate_denise_alignas.sh` (old parser from `a11081f3`, pre-D1 tree `443065d0`): unmutated 53 fields PASS; **M-B3a** (`den_line`'s reset line removed) **FAIL** naming `den_line`; the old parser on that mutant **PASSES over 50 fields** (the hole); **M-B3b** (unreadable member) **FAIL** "could not read"; the amended check before D1: 53 PASS. ALL AS EXPECTED.
- **M-C5**: `python3 -I -B a64.py --selftest` and `-O` both rc 0 (30 "selftest ok" lines in all); a wrapper `objdump` that rewrites one `cmp` in `memcpy.isra.0` to `ror` makes the tier check exit **5** ("INTERPRETER REFUSED ... unknown mnemonic ror").
- Earlier-release code/check mutants: `mutate_window_check.sh` on K's ELF **9 of 9 killed** (P36-P41, P43a, P43b, P44), controls as required; `mutate_window_code.sh`: **18 killed of 20 run** (W1-W4 differ on every title with the same counts as before: 12,800/11,265/6,000; 11,701/7,805/5,474; 11,918/9,634/5,485; 12,800/11,265/6,000; W5-W11 incl. W10a-d killed; M-1, M-2, M-3, M-6 killed; M-4 and M-8 equivalents), the declared ones declared. R0524, R0525 (bench build dir given as an absolute path), R0526 (50 of 50 after the fix of Deviation 4), R0527 and R0528 runners: rc 0 (`logs/r0532g3a2_earlier_*.log`).
- `docs/check_citations.py` on the committed tree (`logs/r0532g3a2_check_citations.log`): rc 1 with **nine** failures, the same nine as at HEAD (four quotes and three line checks against `docs/adr/0072-presentation-detached.md`, the `memcpy` call-site sweep, the Release Document's Gates row); **no layout failure** (the sweep passes). Spec 2.5 says every other failure is fixed or recorded with its cause in the Gate 4 record: they are Gate 4's, unchanged by A2.

## The sitting's kernels (spec 5; built from the committed trees; nothing from the prototypes)

All four configured as the previous Gate 3 did (`AMINDS_BRINGUP_STAGES=OFF`, `AMINDS_LAYOUT=default`, toolchain file absolute, the Kickstart ROM and *State of the Art (Spaceballs).adf* by name, no content bytes in the tree), in git-ignored `build-*` directories at the repository root. Toolchain `arm-gnu-toolchain-15.2.rel1`.

| | kernel | path | bytes | sha256 | provenance |
|---|---|---|---|---|---|
| C | `r0532-ctl` | `/home/francesco/projects/Aminds/build-r0532g3a2-ctl/kernel8.img` | 894,060 | `9066c17906841f44f5b4d7c1b48727dba2e779eb670c93c2311e1f810d5349cd` | commit A `443065d0` (worktree under the scratchpad) |
| K | `r0532-bench` | `.../build-r0532g3a2-bench/kernel8.img` | 891,996 | `4ab0bb435b1649e3fcb195af4d185ed343798bb81113c82d552701162e4cfab3` | commit B `16ffce03` |
| K-hash | `r0532-hash` | `.../build-r0532g3a2-hash/kernel8.img` | 912,040 | `12fddc4179ea09fb3898cd7f63d384d3054dc18730741b4037dff8b14dd8e723` | commit B `16ffce03`, `AMINDS_BOARD_HASH=ON`; its banner reads ` board-hash=on id=16ffce03f0f80c75be08541e90378a141faac7cf` (no `-dirty`) |
| R | `r0528-ins` | `.../build-r0532g3a2-ins/kernel8.img` | 894,612 | `2a79bcd2a910b4c536508c901d957ae54fd5c1b826e69d532e4c000ad81dac57` | `d5420e39` + `docs/a2_prototypes/iii.patch` in a scratch worktree (applied with offsets -15; not a committed tree); **patch sha256 `ce0d88d6cac2498934b0729a29d18485524983b8fe734952b0108c9016b75e18`**; `git diff --stat d5420e39 16ffce03 -- src include`: 15 files, 281 insertions, 18 deletions (`logs/r0532g3a2_diffstat_R_K.log`) |

K, C and R reproduce the prototypes' identities exactly (894,060 `9066c179...`; 891,996 `4ab0bb43...`; 894,612 `2a79bcd2...`), the K-hash differs from the prototype's (912,048 `a0d6ba07...`, built from a dirty tree) by the clean build-id text. Build time about 15 s each. Each image's ELF is beside it (`aminds_rpi4_boot.elf`).

## Deviations from the specification, stated plainly

1. **Tier check, inline case.** Spec 2.3 says that if the call sites are inlined `analyse.py` "requires the region count instead, written at Gate 3". I did **not** write it: no image of the sitting is inline (C, K and K-hash call `memcpy.isra.0`; R is outside the check by the spec's own sentence). The tool **fails loudly** (exit 3, tested on R) rather than counting something else. The prototype `analyse_i.py` (hard-coded addresses) is the only region counter that exists; it is not promoted.
2. **Mutant runners write into the repository's ignored directory.** `/tmp` here is a tmpfs that was 100 % full at one point (earlier sessions' scratch, not mine; I deleted only my own); the runners were run with `TMPDIR=build-r0532g3a2-work/tmp` and T-DIFF/T-PICT-W/Oracle outputs went to `build-r0532g3a2-work/`. `mutate_tier_check.sh` takes its work directory as an argument.
3. **A third commit** (C) exists beyond A and B: it carries `mutate_tier_check.sh` (written after B), this file, and Deviation 4. K and K-hash were built from B; C changes no `src` or `include`.
4. **Finding in an earlier release's runner, fixed in the pin text, not in the runner.** R0526's `mutate_denise_record.sh` (JQ8) extracts the second pin's figure with the regex `sizeof(am_machine_t) == N u,   /\* R0526`; the first draft of line 1417 began its comment with "R0532 ...", so the regex failed and the runner stopped with an ERROR (rc 2). I moved R0532's sentence to the **end** of that comment (as R0528 did for its own figure), which keeps the regex valid; the runner is untouched and now passes 50 of 50. `test_disk_drive` was rebuilt and run after this comment-only change; `verify` was **not** re-run afterwards (the change is a comment).
5. A-4's `test_disk_drive` half (stale pin on the host) was not run mutated; the `main.c` half is a build-time kill.
6. `docs/check_citations.py` exits 1 on nine failures unrelated to A2 (see above): spec 2.5 assigns them to Gate 4.
7. I did not edit `INDEPENDENT_COMPONENTS_MILESTONE_STATE.md` or the Release Document (not asked); the spec's §6 run sheet in Italian is Gate 4's.

## Not done (Gate 4 and Francesco's)

The board sitting itself (Parts 1 to 4), the Italian run sheet, `timeit.sh`, `r0532-wb`, and the closure of the register rows.
