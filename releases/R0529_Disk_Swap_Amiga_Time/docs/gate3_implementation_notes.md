# R0529 — Gate 3 implementation notes

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; the Gate Model Policy's default, decided once at Gate 0; the release document and ADR-0071's header say Gate 3 stays Sonnet). No subagent was used; no escalation. Date: 2026-10-04. Tree: HEAD `9887cb78`, **nothing committed**; `src/`, `include/`, `tools/` were R0525's frozen `1a040dfa` before this Gate; `reference/` and `golden/` untouched.

## Verdict, first

**Gate 3 is DONE.** T-DIFF-Z found one difference outside the ratified list (§Finding); Francesco approved on 2026-10-05 ("Approvo") adding it as a fifth intended difference by **Erratum E1 to ADR-0071**, no decision changing; the specification, the test and the notes follow it. Everything passes (table below).

## What was done

**Job 1 — the ratification applied (documents only).** `docs/adr/0071-disk-swap-in-amiga-time.md` (RATIFIED by Francesco 2026-10-04, his words quoted, Decisions 1–4 recorded as decided, clean of Gate 2 history); `docs/adr_history.md` (attempt 1 PASS WITH CONDITIONS C1–C12 on Opus as the rule-14 deviation, revision 2, the ratification); `docs/adr_0071_draft.md` is now a one-line pointer; the fourteen sentences of ADR-0071's §Amends annotated inline in the project's form (`> **[Amended by ADR-0071 (R0529), RATIFIED by Francesco 2026-10-04.]** …`) — ADR-0068 A2 ×8 (A2.D1, `:969`, A2.D5 item 4 and closing paragraph, G4, G8, *What does not change*, `:1095`), ADR-0059 ×3 (A2.3 (6), A3.2 (4), A3.2 (6)), ADR-0061 D6 ×2 (Insert, Eject), ADR-0070 ×1 (R-0070-SWAP); every quotation was re-checked against the source with whitespace collapsed. Release document Gates row 2 RATIFIED, row 3 running.

**Job 2 — the implementation.**

| item | where |
|---|---|
| the unit `am_disk_swap` (eight functions, five `[driver]` members, floor 26 = max(25 + 1, 26), the three `_Static_assert`s) | `include/aminds/am_disk_swap.h`, `src/hal/am_disk_swap.c`, linked in `src/hal/rpi4/CMakeLists.txt` |
| the swap state machine and prints (with the field count; N read from the unit; the refusal; `ks_swap_boundary`; the two `_Static_assert`s and the init beside the boot's `am_disk_io_init`) | `src/hal/rpi4/main.c` (+114/−6) |
| check row (16); R10 (f), (h), (i) amended; (k)–(o) new | `tests/check_component_observation.sh` |
| mutation runner for the check: S01–S27 of the specification plus S28 and S29 added, N1–N3 | `tests/host/mutate_swap_observation.sh` |
| R0525's pinned `ks_disk_swap` (73 lines, sha256 `15737fa1…`, re-derived from `git show 1a040dfa`) in **R0525's own** `tests/host/ref/ks_disk_swap_r0525.inc`; header note and hash check in R0525's `extract_new_driver.sh` (the C7 retarget); `test_disk_io_diff.c` unchanged | `releases/R0525_Disk_Image_IO/tests/host/` |
| T-U, T-X, T-SEQ, T-DIFF-Z, T-ROM, T-V and their scripts | `releases/R0529_Disk_Swap_Amiga_Time/tests/host/` |
| CMake: the four test targets, the extraction step, `rom_crossing` (built, not in ctest), `verify` entries (T-DIFF-Z last), the pinned file in R0525's extraction `DEPENDS` | `CMakeLists.txt` |

`git diff 1a040dfa HEAD -- src include tools` (working tree) lists exactly `src/hal/rpi4/main.c`, `src/hal/rpi4/CMakeLists.txt` and the two new files; `src/machine/`, `am_disk_io`, `am_disk_select`, the storage unit, the exporter are not edited.

## Finding — T-DIFF-Z, resolved by Erratum E1 to ADR-0071

**What differed.** After a swap whose **load succeeded** and whose **insert is then refused**, the new side re-anchors the governor (`gov_prime`, once) and R0525's frozen text does not: R0525's `ks_disk_swap` returns at `[R0479] insert refused` before its final `gov_prime()`; ADR-0071 D3 (6) re-anchors right after the load (the load's 0.7 s stop is far above a field), before anything is known of the insert, which D4 makes N boundaries later. The first diverging record in each of the 100 seeds of the first 1..100 run was `BASE: T … ins=0` / `NEW : G` at the swap boundary of an injected refused insert. The refusal is the harness's injection; on the board it is unreachable (D5), and the guest and the card cannot see the governor.

**Why it was outside the list.** The specification's T-DIFF-Z section listed four intended differences and said the new side's re-anchor count equals the baseline's. It did not; the stop was the rule (ADR-0071 D12).

**How it was resolved (Francesco, 2026-10-05, "Approvo").** (1) `docs/adr/0071-disk-swap-in-amiga-time.md` carries **Erratum E1 to ADR-0071** after its status block, in the form of ADR-0068's E1 (register E-0071-1; no decision changes), and `docs/adr_history.md` records it. (2) The specification's T-DIFF-Z section states the **fifth intended difference** exactly. (3) `test_swap_diff` discounts exactly that one re-anchor in its normalisation **and asserts it**: for every seed, the re-anchors discounted on the new side equal the injections consumed by an insert that follows a load that succeeded, equal the refusals the baseline printed (the re-insert of a refused swap, which also consumes an injection, is counted apart: no load ran, nothing is discounted). The diagnostic mode used to show that nothing else diverged is **retired**: with the discount in the normalisation it is the plain run. Before the erratum, with the discount applied by the diagnostic mode, seeds 1..100 (568,304 boundaries) and the slow-insert accounting (seeds 1..20) showed no other divergence; now the plain runs pass (table).

## Deviations (the ADR governs)

1. **T-DIFF-Z's finding** — a divergence, not a deviation of the text; resolved by Erratum E1 (above).
2. **`verify` order:** the T-DIFF-Z commands are beside R0525's T-DIFF (after T-SEQ), where the specification put them.
3. **S28, S29** added to the specification's 27 mutants (the header's `FLOOR >= WRITE` assertion; the refusal's busy test deleted): 29 in all.
4. **T-V** is implemented for all twelve of the specification's variants. V5 (the interval counted in `timing.frame`) is a variant in which the *unit* reads the machine's frame through an added global that the driver edit sets (the real unit cannot see the machine; that is what the variant breaks); V9 moves the load into `ks_swap_boundary`; V10 edits the harness's **transcription** of `ks_field`'s statements (T-SEQ's `do_boundary`), not extracted text, so it shows that T-SEQ is sensitive to the order it transcribes — that main.c's order is that order is pinned by the check's R10 (f) and mutants S19–S20; only T-SEQ is asked to kill V10 (T-DIFF-Z never has a gesture in an interval), and T-DIFF-Z's prelude cannot compile V6's edit (its `kbd_input_disk_select` returns `void *`), so T-SEQ alone kills V6.
5. **T-X** runs its sweeps in four forked shards (each case builds its own machine); the eject-offset sweep checks the *shape* — a sharp, single transition of sector 7 at 545 words into the write, no sector ever torn, B untouched — over all 560 offsets at N = 26 and N = 100, rather than a threshold typed in.
6. **T-ROM's "before" numbers** reproduce only with Gate 0's exact scratch script (the numbers depend on the file's text through the guest's timing): `tests/host/startup_x3.txt` is the first 569 bytes of `docs/gate0_scratch/x3_startup_script.txt`, byte for byte; `startup_idle.txt` (a `Wait 150` first, then the same writes) is new and is the one the idle-phase sweep uses (the command Gate 1 left to Gate 3: AmigaDOS's `Wait`).
7. **The `_Static_assert`s** in `main.c` are inside `ks_storage_load`, beside the init call, as the specification says (block scope).
8. The hash-image link: `am_disk_swap.c` is linked into both images; the hash image's symbol table holds no `g_swap`, no `ks_swap_boundary`, no `am_disk_swap_*` (the linker drops the unit; the bench image holds `g_swap` in `.bss`).

## Bugs found (author bugs in this Gate's own tests, none in the unit or the driver)

- T-SEQ (4)/(6): the harness ran one boundary too few before the insert (an off-by-one in the test, caught by its own absolute expectation).
- T-ROM: the first run counted "identical to the guest's writes to A" with an extra clause X3 does not have, and ran one field past `f_end`; both removed, X3's rule restored (equal to A's sector at the same LBA in the control run); the numbers then matched Gate 0's exactly.
- The R0462 harness prints a `[PASS] seed_rotation` line on every call (thousands in T-X): swallowed by T-X, one line, documented in the file; every other line and every FAIL passes through.
- `make` recipes cannot carry an apostrophe in an `echo` string: the `verify` echo lines of the new tests avoid them.

## Results

All on the **working tree** (uncommitted; images carry `-dirty`; Gate 4 builds from the committed tree). Logs in `logs/r0529_*`.

| what | result |
|---|---|
| build `build-r0529` (configured like `build-r0525`) | all targets build, no warning in the new code |
| T-U `test_swap_unit` | **PASS**, 74 checks (floor 26 = max(26, 26) tied to `AM_DRIVE_WORD_CCK` and `AM_TIMING_CCK_PER_FRAME_PAL`; N = 26..120 exact; wrap) |
| T-X `test_swap_crossing` | **PASS**, 9 groups, 31 s: Gate 0's six pinned hashes equal the computed ones; zero-time swap crosses (S1a–c, S2); every N 26..120 × four writes, B `67554845` untouched, A lost never torn, DSKBLK raised with the drive empty; the eject at every word 1..560; sense nibbles 7 E E E 6 7; /KBRST in the interval; the 16,383-word write: DSKBLK 1,834,807 cck after the eject, margin 6,617 cck at N = 26, still in flight at 25 fields; the write across the insert: B gains exactly sector 9, the guest sampling first leaves B untouched |
| T-SEQ `test_swap_seq` | **PASS**, 2,875 checks: eject at F, insert at exactly F+N for every N 26..120 × seven gesture boundaries; the five outcomes; the refusal at j = 1, N/2, N−1 and the new swap at j = N; /KBRST in the interval; nothing written while empty; persistence and the frame-keyed cadence after the insert |
| T-DIFF-Z `test_swap_diff` (`logs/r0529_swap_diff.log`) | **PASS**: seeds 1..400, 2,284,688 boundaries compared, every coverage counter non-zero (7,935 refused inserts each asserted: discounted re-anchors = injections consumed after a load that succeeded = refusals the baseline printed); constructed corner (a swap whose own persistence clears a pending retry, /KBRST in its interval) PASS; slow-insert run (seeds 1..20) PASS, exactly one extra re-anchor per completed insert; no-swap run (seeds 1..100, 584,658 boundaries) PASS |
| T-ROM `run_rom_crossing.sh … all` (687 s) | **PASS**: X2's pin, DF0 polled every 25 fields (60 selects, min = max = 25) = `AM_DISK_SWAP_POLL_FIELDS`; snapshot 711, first write 712 (Gate 0's); **before** 9/8, 6/6, 3/3, 2/0, 3/0 (Gate 0's numbers exactly); **after** 0/0 in 55 scenarios (N = 26 and 100 over k = 3..27; N = 27, 40, 50, 75, 120 at k = 3, 5, 8, 14, 40); the delayed image polls at 25 (min = max = 25); the idle-phase sweep at N = 26, 25 phases: DF0 selected ≥ 1 time in the interval at every phase (29 times each) and B untouched at every phase |
| the check `tests/check_component_observation.sh` | **PASS**, 16 rows |
| `mutate_swap_observation.sh` | **29 of 29 mutants killed** on the named row, N1–N3 as required |
| R0524's runner, unedited | 59 + 17 killed, every control as required |
| R0525's runner, unedited (bench dir = `build-r0529-bench-rpi4`) | 62 + 8 killed, every control as required; no mutant of R0524 or R0525 needed amending |
| R0525's `disk_io_diff` (retargeted) and R0525 suites | PASS (`disk_io_diff 1 100` and the full 400-seed ctest run) |
| guard scripts, unedited | `check_board_hash` 12/0, `check_input_integration` 10/0, `check_input_boundary` 8/0, `check_kbd_reset` 8/0, `check_uart_overrun` 12/0, `check_pointing_integration` 6/0, `check_r0463_line_spelling` 11/0, `check_storage_confinement`, `check_fatfs_call_sites`, `check_no_dynamic_allocation`, `check_hash_coverage`, `check_bus_discipline`, `check_reference_frozen` all pass — the specification's reading ("expected to pass unedited") is now a result |
| `ctest` | **205 of 205 pass** (`swap_diff` the full 400 seeds) |
| `verify` (`logs/r0529_verify.log`) | **0 `[FAIL]`; 30,250 `[PASS]` lines, 30,435 lines containing PASS** (R0525: 30,219 and 30,404 — the 31 more are T-U, T-X, T-SEQ, row (16) and the T-DIFF-Z entries) |
| bench image `build-r0529-bench-rpi4` (rebuilt clean, `r0529-bench`, `AMINDS_BOARD_HASH=OFF`, `AMINDS_DISK_IMAGE=wbtest.adf`; banner `disk=wbtest.adf`) | builds; `check_rpi4_boot_image.sh` **40 PASS / 0 FAIL** |
| hash image `build-r0529-rpi4` (rebuilt clean, `r0529-hash`, ON, `joy.adf`) | builds; boot check **40 PASS / 0 FAIL**; symbol table holds no swap symbol |
| T-V `mutate_swap_driver.sh` | **12 of 12 variants killed**, the unedited text as the control (V5 and V9 by both T-SEQ and T-DIFF-Z, V10 and V6 by T-SEQ alone: Deviations 4) |
| R0525's own T-V `mutate_disk_io.sh` (21 variants), after the extraction amendment | **21 of 21 variants killed**, unedited (`logs/r0529_r0525_disk_io_variants.log`) |

The build log carries six `-Wstringop-overflow` warnings at link time in `freestanding.c:164` and `am_sha256.c:106` (the `snprintf` into `g_dump`): pre-existing, seen since R0504, not from this Gate's code.

## Owed to Gate 4 (not done here)

The acceptance set at ε = 0 on the committed tree; the cost of an idle boundary (R0524's recipe) and the insert's host time; `git diff --exit-code -- golden/`; the build from the committed tree (no `-dirty`); the Italian run sheet (with the burst instruction, C9); the sitting. 
