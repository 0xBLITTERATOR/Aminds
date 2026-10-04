# R0524 — Gate 3 implementation notes

**Model in force: Sonnet** (`claude-sonnet-5-5`; the Gate Model Policy default, Gate 0 found no new architecture). No subagent was invoked and no fallback was observed. Manifest v2.1 governs. The design is Amendment A1 to ADR-0068, **RATIFIED by Francesco 2026-10-04** ("Ratifico Aq e Adr-0068", revision 2, tree `5ce41295`); the names, places and tests are those of `specs/input_halves.md` revision 2.

- Nothing here was run on the physical board. Bare-Metal Target Validation of `r0524-hash` and `r0524-bench` (and the board comparison, register R-0524-BOARD, carried to R0525's sitting) is Francesco's.
- Gate 4 and Gate 5 are not declared here. The images carry `-dirty` ids (`5ce41295…-dirty`); the orchestrator rebuilds after the commit.
- Nothing was committed: the tree is left for the orchestrator.

## Job 1 — the ratification applied (documents only)

- `docs/adr/0068-hal-models-at-the-barrier.md`: the header gains the one-line note beside the Erratum; the amendment's clean text is appended as `## Amendment A1 (R0524) — the input port's two halves and their one hand-off` (Context, Decision, What does not change, Amends, Alternatives, Consequences, Register; the Gate 2 history is not in it, per Francesco's rule); seven inline annotations `> **[Amendment A1 (R0524), RATIFIED by Francesco 2026-10-04.]**` follow the paragraphs holding the sentences of §Amends (D3: the queue's tail at entry, Reach, and the ADR-0070 annotation of D3; D4: "Only `am_input_port_boundary` pops", the recovery and "Then it reopens the queue"; D8: check (4) and the list's second check, the guards rule).
- `docs/adr/0070-board-hash-against-host-run.md`: D3 and D9 annotated (the sink's three entry points are reached from the one dispatch over what `port_take` yields).
- `docs/adr_history.md` (this release): attempt 1 PASS WITH CONDITIONS C1-C7, revision 2, the ratification.
- `R0524_Input_Host_Halves.md`: Gates table, row 2 DONE/RATIFIED, row 3 running.

## Job 2 — what was implemented

| spec | where |
|---|---|
| §1, §4 the header | `include/aminds/am_input_port.h`: comments only. Every member carries `[host]` or `[machine]` (10 + 8); the header text names the two halves, the one hand-off, the one dispatch and the OWNERS paragraph. `sizeof` and every offset unchanged. |
| §2 `port_take` | `src/hal/am_input_port.c`: `port_take_stage_t` (named stages, `TAKE_START` = 0), `port_cursor_t`, `port_take` with the comment the spec orders, placed after `am_input_port_push_pointing`. Started from `docs/gate0_scratch/am_input_port_take.patch`; differences: named stages instead of `0u`...`7u`, braces and one statement per line (the check anchors need it), the comment. |
| §3 the boundary | steps 2 and 3 are one block: `memset(&cur…)`, `while (port_take(...))`, one `switch` dispatch. The locals `n`, `code`, `d` are gone. The file's header comment gains the sentence naming the halves. |
| §5.1 `tests/check_input_boundary.sh` (4) | (4a) the boundary's order and the dispatch's one-of-each; (4b) the hand-off's order and "the flag cleared first". Positions are character offsets (`perl`). Header comment and pass/fail messages amended; nothing else in the script changed. |
| §5.2 `tests/check_board_hash.sh` (5) | `reach` replaced by the three tests (the one dispatch, the recovery stages' three kinds and the queue stage, `port_take` enters no model and records nothing). Header comment and messages amended. |
| §6 `tests/check_component_observation.sh` | new: nine rows, rules R1-R8, the three named exceptions F4, E-PROF, E-REFUSED; the check embeds its Perl analysis in the bash script and prints `[PASS]`/`[FAIL]` per row. `verify` line and echo banner added beside `check_board_hash.sh`. |
| §6 the runner | `tests/host/mutate_component_observation.sh`: M01-M59, Q1-Q17, controls N1-N4, scratch tree, anchors checked. |
| §7 `test_input_halves` | `tests/host/test_input_halves.c`, `tests/host/ref/am_input_port_head.c` (verbatim; sha256 `c58adf93e8ea142cbd039d5c7d93b076ccaa21a9c820e8223e17b112f3d31552`, git blob `bff6b7193b934d7b3326b5fda0b5d005684522a4`, identical to `src/hal/am_input_port.c` at `96a8c61b`), `tests/host/mutate_input_halves.sh` (T4). CMake: the `r0524_port_head` OBJECT library with the `head_*` renames, `test_input_halves`, `add_test(input_halves)`, a `verify` line, the `verify` DEPENDS entry. |

T1 start-up compares the reference's sha256 (computed by CMake at configure time from the file, `CMAKE_CONFIGURE_DEPENDS`) with the one pinned in the test; a changed copy fails before any comparison.

## Results (build `build-r0524`, Release; logs in `logs/r0524_*`)

| item | result |
|---|---|
| `test_input_halves` (T1-T3) | **26 checks, 0 failed** (`r0524_test_input_halves.log`). T1: 400 seeds x 4,000 operations, 394,954 boundaries, 24,797 bursts of 4,090-4,160 pushes (the real capacity), 0 divergent seeds; coverage all nonzero: refused 977,048,235, recoveries 23,951, BREAKs applied by a recovery 522,503, DEV_STATUS 279,533, RESET 141,544, pushes made during a recovery 995,511, /KBRST resets 167,340. T2: the 4,096 queue events then BREAK 00, 40, 7F, BTN 0, SW 0, DEV_STATUS 1, 3, RESET, equal on both ports. T3 (a)-(e) pass. About 67 s per run. |
| T4, `mutate_input_halves.sh` | control passes; **V1 300/400 seeds diverge** (the number Gate 0 measured), **V2 400/400**, **V3 300/400**: all killed (`r0524_input_halves_mutations.log`) |
| `check_component_observation.sh` on the real tree | 9 checks `[PASS]` |
| its runner | **59 of 59 mutants killed, 17 of 17 of the amended assertions**; N1-N4 as required (`r0524_component_observation_mutations.log`) |
| `check_input_boundary.sh`, `check_board_hash.sh` | pass (7 + summary, 11 + summary) |
| `test_input_port` | 41 checks, 0 failures (unedited) |
| `test_hal_boundary` | 49 checks, 0 failures (unedited) |
| `test_exporter_record` | 38 checks, 0 failures (unedited) |
| `test_board_hash` | 34 checks, 0 failures (unedited) |
| `test_board_method` | 31 checks, 0 failures (unedited) |
| ctest | **197 of 197** (R0522's 196 plus `input_halves`): 195 ran with `-j3`, `storage_rpi4` and `writeback_span` serially (`r0524_ctest_parallel.log`, `r0524_ctest_serial.log`) |
| `verify` | **PASS, exit 0, 0 `[FAIL]` lines**, 30,359 lines containing PASS (30,174 of them `[PASS]`) against R0522's 30,321 (`releases/R0522_Board_Hash/R0522_Board_Hash.md:105`): +38, of which 36 are the new work (the 26 checks of `test_input_halves` and the 10 `[PASS]` lines of the new check, its nine rows and its summary); the other 2 are not attributed (R0522's count was taken by its own method); build dir `build-r0524`, Release (`logs/r0524_verify.log`) |
| `r0524-hash` image (`build-r0524-rpi4`, `AMINDS_BOARD_HASH=ON`) | built; `tools/check_rpi4_boot_image.sh` **40 PASS / 0 FAIL** (`r0524_bootcheck_r0524-hash-rpi4.log`); `board-hash=on id=…-dirty` in the image; `kernel8.img` sha256 prefix `dd4c3a41…` |
| `r0524-bench` image (`build-r0524-bench-rpi4`, OFF) | built; boot check **40 PASS / 0 FAIL**; no `bh_*`/`am_inrec_*` symbol (0); `kernel8.img` sha256 prefix `68a9ebf3…` |

Both image builds had the same six LTO `-Wstringop-overflow` warnings as R0522's (`freestanding.c` x4, `am_sha256.c` x2), none new. Configure options are those of `build-r0522-rpi4` and `build-r0522-bench-rpi4` (toolchain file, 15.2 toolchain, ROM in place, `AMINDS_DISK_IMAGE=joy.adf`, `AMINDS_VSYNC_PROBE=OFF`, `AMINDS_VSYNC_ALIGN=OFF`), with `AMINDS_IMAGE_NAME` `r0524-hash` and `r0524-bench`. The frozen test files of R0520, R0521 and R0522 are untouched (`git status`). `check_kbd_reset.sh`, `check_pointing_integration.sh`, `check_input_integration.sh`, `check_uart_overrun.sh`, `check_hash_coverage.sh` are byte-unchanged and pass inside `verify`.

## Deviations from the spec (the ADR governs; none changes a decision of A1)

1. **R4c is reported by group**: an alias of `am_input_port_t *` in a host or wiring function fails (2), in a machine function (3). The spec assigns M41 to (2) and M19 to (3) without saying how R4c splits.
2. **E-PROF's "sites" are pinned by enclosing function**, not by line number: `am_engine_prof_quiet_clocks` once in `den_replay_range`; `AM_ENGINE_PROF_BEGIN`/`_END` once each in `den_tick` and `den_quiet_run`, twice each in `den_replay_range` (4 + 4). Line numbers move with every edit of `am_denise.c`; the function does not. The count or a site changing fails, as the spec says.
3. **The comment stripper of the new check is a single-pass tokenizer** (strings and character literals neutered, then `/* */` and `//` removed), not the siblings' `sed '//'` then `perl '/* */'` pair, which mis-strips a block comment that contains `//`. The siblings' stripper is kept in the two amended scripts. The failure rule (an empty stripped text fails, with the check's number) is as specified.
4. **R1 and R2 on whole-file rows (4), (7), (8)**: R1 reads the file's whole stripped text (typedefs and prototypes included), R2 the function definitions; the spec says "the group's text". Both pass on the real files; R1 is the stricter reading.
5. **N4** is realised as two controls the spec's wording allows: a wiring function naming a machine-owned member passes (exempt by name), and `kbd_input_port()->count` in a comment of `main.c` passes R8. That `bit_get`/`bit_set`/`bit_clr` end on their own line is shown by the real tree passing (2): a parser that ran them to the next column-0 `}` would read `am_input_port_init`'s `port->kbd` into the host group.
6. **M27** requires, besides check (3) failing, that all seven pairs (`am_input_port_boundary`, each of `reset_pending`, `count`, `head`, `q`, `dev_pending`, `down`, `recovering`) are named in the output; the runner asserts it.
7. **T3 sets the recovery's words directly** (white box) for case (a): the three queue events are pushed, then `recovering`, one `down` bit, `dev_pending` and `reset_pending` are written, because T2 already builds the same state by real refusals at the full capacity.
8. **T1's "recoveries" counter** counts boundaries that start with `recovering` set (one count per boundary), and "observer pushes during a recovery" counts the observer's and the sink's pushes made while the model call index is past the queue's events.
9. **`mutate_input_halves.sh` takes the build directory as a second argument** (it links `libaminds_machine.a` from it) and builds the scratch variants with `cc -O3`.
10. The check prints one `[INFO]` line (G and its macros, derived) that is not a check; the runner and `verify` count only `[PASS]`/`[FAIL]`.
11. The check also fails a check that produced no result (a row that fell silent), beyond the spec.

## Bugs found while implementing (all mine, none in the shipped tree)

- `test_input_halves` T2 first called `am_machine_init` a second time on machines already initialised by T1: it returns an error on a non-zeroed machine. Fixed with one helper (`machines_ready`) that zeroes, initialises and resets, as `test_input_port`'s `setup` does.
- The two `verify` echo lines I added first held apostrophes (in "port's" and "Paula's") and parentheses; the recipe's shell mangled the first (`ports\ two\ halves`) and stopped the first `verify` run at the second with `Syntax error: ")" unexpected` (28,922 PASS, 0 FAIL up to that point, `logs/r0524_verify.log` was overwritten by the rerun). Reworded without apostrophes or parentheses; `verify` rerun in full.
- My first edit of the mutation runner left two stray lines (a dead edit with a count of 9999 and an unused regex); removed before the first run.

## Observed

- T1 runs about 67 s on this host (the bursts make the live-window comparison long), which `verify` and `ctest` both pay; the spec's 400 seeds x 4,000 operations is kept.
- The check script takes 0.2 s; the whole runner (76 mutants and the controls) 18 s.
- Cost: not measured at Gate 3 (Gate 4 reports the host micro-benchmark, spec §8.6).
