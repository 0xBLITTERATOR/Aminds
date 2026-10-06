# R0528 — Gate 3 implementation notes

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`), as Gate 0 decided for Gate 3, with the Release Document's re-decision triggers. **None fired**: T-DIFF is byte-identical, T-PICT equals HEAD on all three titles flip by flip and row by row, the inline drain changed no output, no Gate 2 finding about the instruments' class, no board sitting yet. Gate 3 opened and ran 2026-10-06 and 2026-10-07 on the tree under `main` at `b95c68e6`; **nothing is committed** (the working tree carries the change). No Opus or `gate-deep-investigation` invocation was needed; no rule-14 deviation.

The authority was ADR-0072 as ratified by Francesco on 2026-10-06 ("ratifico ADR-0072, 1–7 sì", `docs/adr/0072-presentation-detached.md`) and `specs/presentation.md` revision 4 **with Form H** (Question 7). Read the spec's section 11 for the places where the implementation read it differently; this file has the evidence.

## 1. Job 1 — the ratification applied (documents only)

- `docs/adr/0072-presentation-detached.md` — the clean ratified text: status RATIFIED with his words; the Gate 2 history out; D8 is Form H alone, Form C is Alternatives 13 (its measured costs kept); the Register decided (C-PRES-PICT decided, C-PRES-MIX open with *Components on Cores*, C-0069-FLD not restated, C-PRES-2WRAP not opened); the Decisions recorded as decided (Q1, Q2, Q3, Q4, Q6, Q7, the §14.2 reading; Q5 as decided at Gate 0).
- `docs/adr_history.md` — attempts 1 and 2 FAIL (B1), attempt 3 PASS WITH CONDITIONS (C1–C6), revisions 2–4, all on Opus as Gate 0 decided, and the ratification. `docs/adr_0072_draft.md` is a one-line pointer.
- 22 inline annotations (`> **[Amended by ADR-0072 (R0528), RATIFIED by Francesco 2026-10-06.]** …`) in ADR-0044 (1), 0046 (1), 0058 (2), 0066 (8: Amend 4's four sentences, Amend 5's two, Amend 12's two), 0067 (4), 0068 (3), 0069 (3). **Amend 8** (the code comment of `am_machine.c`) and **Amend 11** (the sink headers and the size guards) are code and were done in Job 2. The ADR cites the **pre-annotation** line numbers of those ADRs (it says so in its Context); the annotations sit after the paragraph or list item that holds each sentence.
- Release Document: Gates row 2 RATIFIED, row 3 running, a ratification paragraph. Specification: title and authority paragraph say RATIFIED, Form H; section 11 added.
- `docs/check_citations.py` now runs through `docs/run_check_citations.sh`, at a scratch git repository of the base tree (the specification and the ADR cite `file:line` of the tree before the change, which Gate 3 edits), with the current ratified ADR copied in and checked beside the reviewed revision-4 draft: **151 quotations, 453 citations, SW1–SW13, exit 0**; it also checks that the ratified body carries no Gate 2 history and that 22 annotations exist.

## 2. Job 2 — what was built

| where | change |
|---|---|
| `include/aminds/am_present.h` (new) | the log, **Form H** (no `clock` member): `sizeof(am_present_log_t)` 962,600, `am_pres_row_t` 1,848 |
| `am_bus.h`, `am_machine.h` | `am_bus_t.pres`; `am_bus_present_start`, `am_bus_present`; `am_machine_present_start` (no public drain) |
| `am_bus.c` | `bus_pres_make_room`, `bus_pres_push_row`, `bus_pres_push_sample`, the drain, the producer branches in `am_bus_deliver_rows` / `am_bus_deliver_samples`, the refusals in the display attach/detach, `bus_audio_change`, `am_bus_den_defer`, the drain before a sink changes |
| `am_machine.c` | the step's refusal and last-statement drain; `am_machine_reset` = wrapper over the static `machine_reset` (refusal in the body, drain after a successful one); `am_machine_present_start`; the hash-exclusion line `am_bus_t.pres` |
| `am_denise.c`, `am_denise.h`, `am_chipset.h` | the replay's latch `reset_instr_seen` (set by `RESET_INSTR` only, cleared at the replay's end, not by `am_denise_reset`), `am_den_row_t.flags`, `am_display_line_t.flags`, `ring_peek` / `last_row` copy the flag |
| `tools/refexport/refexport.c` | the stamp (`flags & 1` → `vpos` 0, new-machine build only) and `am_machine_present_start(&s->m, &g_plog)` in `rx_run` after both sinks attach |
| `src/hal/rpi4/main.c`, `guest.c`, `guest.h` | `gov_field_at(lace, lof, cck)` the shared body, naming no machine object; `gov_present_gated`, `gov_present_and_track`, `gov_arm_instrument` take values; `gov_field_paced` its wrapper (compiled only where a stage uses it); `ks_field` calls `gov_field_at(g_pres_log.field_lace, g_pres_log.field_lof, g_machine.timing.cck)`; `g_pres_log` static; `guest_set_present_log` (a setter, so `guest_run_kickstart`'s signature is untouched); `ks_on_status` prints `pres_inline=` and `pres_peak=rows/samples` |
| sink headers, `am_chipset.h`, `mmu.h` | contract text; `sizeof(am_machine_t)` **1,486,008** (compiler's figure = Gate 1's) in `main.c:214` and its comment, `mmu.h`, `test_disk_drive.c:1405, 1417` |
| `tests/check_component_observation.sh` | row (17) R16 (a)–(h), R17 by object, R18; R14 amended; R15 (a) and (b) amended (below); rows (9)/(15) header text |
| `tests/check_input_integration.sh` | clause (2) `gov_field_at(`; clause (3) `N_SELF` comment (it is 0) |
| `CMakeLists.txt` | `test_present_unit` (target, ctest, `verify` line) |

## 3. Choices Gate 3 made (all recorded in spec section 11)

1. **Form H, so no clock word.** The request listed "the clock carried in the log"; that is Form C's. Form H reads the clock where HEAD does, in `ks_field` (R16 (g) pins it).
2. `bus_pres_make_room(bus, rows)` drains only when the ring about to be appended to is full (the prototype's behaviour; reproduces X9's **11,856** exactly).
3. Both read indices advance **after** the callback (ADR D3, T-FULL (d)); the spec's §1.2 table wording for samples differed.
4. `am_machine_reset` is a wrapper (as `am_machine_step` is over `machine_step`), **so that R0527's frozen runner `mutate_paula_backedge.sh` keeps its anchor text** untouched. R15 (a)/(b) of the live check name `machine_reset` for the sync call and the flag read.
5. The log branch of `am_bus_deliver_rows` is on one line and `bus_audio_change` drains before the flag test, **so that R0526's J31–J33 and R0527's JP02 keep their anchors** — no frozen runner or test was edited. Edited frozen files are the spec-listed ones only: `test_disk_drive.c` (1405, 1417, with R0526's `/* R0526` extraction text kept) and `check_input_integration.sh`.

## 4. Findings beyond the spec

- **Two guard assertions the spec's sweep (SW9) did not list**, amended where they live: `check_component_observation.sh` R15 (a) (`am_bus_present_start` calls `am_bus_paula_sync`) and `check_denise_process_structure.sh` (5)(9) (`reset_instr_seen` is not assigned in `am_denise_reset`, the cursor's precedent).
- **Spec §6's table was wrong about three code mutants.** The reset's drain removed is **not** killed by T-DIFF (c) (the next step's drain delivers the reset's output at the same logical point); the latch not cleared is **not** killed by T-STAMP's RESET-loop ROMs (a RESET executes in every line); `RESET_MACHINE` setting the flag is an **equivalent mutant** (a `RESET_MACHINE` entry sits only in a reset-only record, which makes no row and never reaches `den_apply_entry`). Two unit assertions now kill the first two (`test_present_unit.c`: T-NOLOG (reset), T-STAMP (unit)); the third is declared.
- **Q6** was asked for Form C and answered yes; under Form H C-0069-FLD is not restated, so the acceptance has nothing to apply to in this release (recorded in ADR Decisions).

## 5. Evidence (all on the final working tree; logs in `logs/r0528_*`)

| what | result |
|---|---|
| **T-DIFF** (a) 512-row log, three titles at 12,800 / 12,000 / 6,000 fields, `cmp` of manifest, rows, raw audio, barrier file with groups | **byte-identical**, 12 of 12 (`tests/host/diff_titles.sh`, `logs/r0528_tdiff_a.log`); base exporter's F lines equal `golden/` 12,800 / 12,000 / 6,000 |
| T-DIFF (b) 64-row log (`inline64.sh`) | byte-identical; **`inline_drains` 11,856 on *State of the Art*, 0 on the others** (= X9) |
| T-DIFF (c) R0522's `t7b_script.txt` (all event kinds, `key reset` at field 30), 120 fields | byte-identical |
| **T-PICT** Form H against HEAD, flip by flip and row by row | *State of the Art* 12,800 flips `4be2baf2c4716c47`; *Capricorn One* 11,265 `864df0cdceb7dd1d`; *Workbench 1.3* 6,000 `94c8e9d2640d11e7`; **0 differing flips, 0 differing rows**; markers = `fields_closed` (12,800 / 12,000 / 6,000), 0 FIELD hooks without a marker, `am_fb_rpi4_sink`'s `on_frame` non-NULL asserted; same under the 64-row log |
| **T-STAMP / T-CASEA** (`stamp_case_a.sh`) | all 1,200 F lines and `END total` equal the Reference's (`b04800c6d3c5923e`, `12fd7d7beb549135`); HEAD differs on 1,200 of 1,200; case (a) **25 and 40**; the dependency assertions hold on both ROMs |
| **T-FULL, T-SINKRESET, T-NOLOG, T-STAMP (unit)** `test_present_unit` | 60 checks, 0 failures |
| **check row (17) mutants** (`mutate_presentation_check.sh`) | **34 of 34 killed** on their letters (P01–P27, P30–P32 + P32b, P34 + P34b, P35); controls PN1, PN2, PN2b pass; P28, P29, P33 (Form C) declared not applicable; PQ1–PQ5 declared |
| code mutants (`mutate_presentation_code.sh`) | **7 of 7 killed**, JC7 declared equivalent |
| earlier runners rerun unedited | R0524 75, R0525 70 (observation) and 21 (`mutate_disk_io`), R0526 50 and 18 (`mutate_denise_code`), R0527 35 and JP01–JP11, R0529 29 and the swap-driver runner, R0530 ML0: all pass / all killed |
| structural scripts | `check_bus_discipline` 19/19, `check_denise_process_structure` 17/17, `check_interlace_gating` 8/8, `check_hash_coverage`, `check_input_integration`, `check_input_boundary`, `check_board_hash` pass |
| `ctest` | first full run (`-j4`, an earlier state of the tree) **217/217**; final run **216/217**: `write_sectors` failed once (`fsck.fat refuses` the card image: four tests build `build-r0528/r0463_storage_images` at the same time under `-j4`; unrelated to this release) and **passes alone and in the serial group** (`logs/r0528_ctest_storage.log`, 4/4) |
| `verify` | **30,882 `[PASS]` lines, 0 `[FAIL]`**; 31,069 lines containing PASS; R0527's 30,881 + 1 (row (17)); ends `Built target verify` (`logs/r0528_verify.log`) |
| images (`build-r0528-rpi4` r0528-hash ON joy.adf; `build-r0528-bench-rpi4` r0528-bench OFF, disk `State of the Art (Spaceballs).adf` — the one the sitting's Part 2 starts by itself) | boot check **40/0 on both**; hash image `kernel8.img` 912,704 B sha256 `1d3098c5…a25aca7c`, bench 891,420 B `e67a2ebc…8ffe`; **built from the uncommitted tree** (the build id says so): rebuild from the clean commit at Gate 4 |
| host cost (`timeit.sh`, Gate 4 item 6, run here for the record) | *Capricorn One* +0.76 % of the mean (+0.90 % of the minimum), *State of the Art* +0.30 % (+0.56 %): inside the stated 0–0.9 %, below the 2 % finding line |

## 6. Not done here (Gate 4 and after)

The clean-commit images and their boot check; the Oracle's `acceptance.sh` on the committed tree; the Italian run sheet; the board sitting (Francesco's); the freeze (register rows, the state file `INDEPENDENT_COMPONENTS_MILESTONE_STATE.md`, which still names ADR-0072 as proposed). `docs/check_citations.py` must be re-run through `run_check_citations.sh` after the final text.

## 7. Scratch trees

`/home/francesco/scratch_r0528/` (2.9 GB): every test that needed a prototype now lives in `tests/host/` (T-DIFF, T-PICT, T-STAMP/T-CASEA, the unit tests, the mutants, `mkrom.py`, `synth_rom.h`); the prototype patch and Gate 0's results are in `docs/gate0_scratch/`. **Deleted** on 2026-10-07, after the last run that could have needed it (nothing in `tests/`, `src/`, `tools/` or the CMake files names it; the Gate 2 evidence script `docs/gate2_attempt2_measurements/census_attempt3.py` and the Gate 0 documents still say where it was, as history).
