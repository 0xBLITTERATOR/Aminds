# R0525 — Gate 3 implementation notes

**Model in force: Sonnet** (`claude-sonnet-5-5`; the Gate Model Policy default, Gate 0 found no new architecture, no escalation). No subagent was invoked and no fallback was observed. Manifest v2.1 governs. The design is **Amendment A2 to ADR-0068, RATIFIED by Francesco 2026-10-04** ("ratifico A2", revision 2, tree `f76d7131`), with his four decisions, quoted: **"1. posticipato a Components on Cores, 2. accetto per ora, 3. prestito, 4. ok includi correzione"** (D1 the second buffer deferred to *Components on Cores*; D2 the ≈ 0.82 s swap stop accepted for now; D3 the lending reading of Manifest §15.6; D4 R-0069-M2's fix folded into R0525, his explicit approval under ADR-0069 Decision 2).

- Nothing was run on the physical board. The sitting (spec §8: Part A R-0524-BOARD, Part B the disk path) is Francesco's.
- Gate 4 and Gate 5 are not declared here. The images carry `-dirty` ids; the orchestrator rebuilds after the commit. Nothing was committed.
- `reference/` and `src/machine/` are untouched (`git status` empty for both). The ROM and the ADFs were used in place by the exporters only, never read, printed or copied by the author.

## Job 1 — the ratification applied (documents only)

- `docs/adr/0068-hal-models-at-the-barrier.md`: the header note beside A1's; the amendment's clean text appended as `## Amendment A2 (R0525) — disk-image I/O's two halves and their hand-off` (Context, Decision A2.D1–D9, What does not change, Amends, Alternatives, Consequences, Register, **Decisions (ratified 2026-10-04)** recorded as decided, with Francesco's words verbatim). Revision narrative (C1–C7, "Revision 1") left out of it and put in the history file.
- Inline annotations `> **[Amendment A2 to ADR-0068 (R0525), RATIFIED by Francesco 2026-10-04.]** …` at the sentences of §Amends: ADR-0068 D5, D7 (two), Register (C-0068-RPO, A-0068-AUDIT); ADR-0063 D3; ADR-0061 D6 (the rule and its table row); ADR-0059 A2.3 (3), A2.3 (5), A2.6, A3.2 (1); ADR-0069 D4, **Decision 2** (the folding approval: "ratifico A2" and "4. ok includi correzione"; the approval is for R0525, R0521's own decision stands) and its Register; ADR-0070's R-0070-SWAP. Sixteen annotations; the amendment's §Amends gained an item for ADR-0069 Decision 2.
- `releases/R0525_Disk_Image_IO/docs/adr_history.md` (attempt 1 PASS WITH CONDITIONS C1–C7, revision 2 with the published-frame change and the pre-ratification prototype, the ratification with D1–D4); the release document's Gates row 2 RATIFIED, row 3 RUNNING.

## Job 2 — what was implemented

| spec | where |
|---|---|
| §1 the unit | `include/aminds/am_disk_io.h`, `src/hal/am_disk_io.c`; 21 owner-tagged members (13 host, 3 machine, 5 published); the history comments of the R0480/R0482 code moved into the header and the persist function verbatim. `src/hal/rpi4/CMakeLists.txt` gains the unit. |
| §2 `main.c` | `ks_quiet`, `g_ks_view`, `g_disk_shadow`, the seven `g_wt_*` words, `ks_write_through_arm`, `ks_sector_differs`, `ks_write_through`, `AM_WT_SECTOR*` removed; `g_disk_io`, `ks_card_write`, `ks_card_load`, `g_ks_card`, `ks_persist` added; `ks_storage_load`, `ks_on_status`, `ks_disk_swap` (same name, signature and guard) and `ks_field` as the spec's tables. `rpo_disk_drain_cb` and `guest.c:1141-1143` untouched (E-RPO, E-STATUS-GEN). |
| §3 the exporter | `tools/refexport/refexport.c`: `rx_state_t.inserted`, the script insert into the spare, the eject case, the power-on bookkeeping; one source, both builds; the log lines unchanged. |
| §4 the check | `tests/check_component_observation.sh`: rows (10)–(15), rules R4a′, R4d′, R9, R10 (a)–(j), R11, exceptions E-RPO and E-STATUS-GEN; header and banner updated. |
| §5 the assertions | `tools/check_rpi4_boot_image.sh` (load and write clauses) and `tests/check_board_hash.sh` (10) (`am_disk_io_insert(&g_disk_io, m)`, `-eq 2`) amended where they live; (7) and the exporter's `L_XI` pattern pass **unedited**. |
| §6 tests | `releases/R0525_Disk_Image_IO/tests/host/`: `test_disk_io.c` (T-U, T-G), `test_disk_io_diff.c` + `ref/ks_disk_head.inc` + `make_disk_io_images.sh` + `extract_new_driver.sh` (T-DIFF, T-DIFF-C), `test_refexport_m2.c` + `ref/refexport_head.c` (T-M2, two executables), `mutate_disk_observation.sh`, `mutate_disk_io.sh` (T-V). CMake: five targets plus the head copy's two exporters; `verify` runs `test_disk_io`, `test_disk_io_diff 1 100`, both T-M2 executables; ctest registers `disk_io`, `disk_io_diff` (the full 400 seeds), `refexport_m2`, `refexport_m2_head`. |

**T-DIFF's references** (pinned, hashes computed again by CMake at configure time): `ref/ks_disk_head.inc` sha256 `6f5550e44cb6487127cebb0d891249fe708b24f4805de75a68e51b6b9223a6d3` (extracted verbatim from `main.c`, sha256 `ffbaa92a…`, git blob `33a0e952…`); `ref/refexport_head.c` sha256 `cac5aeabf88ce178a56792e01daee0181291414c12d0f755e8e70b3db1e8d5e4`, git blob `367440d4657fc0b223d394bbfb2039b985ac024a`. The new side's driver text is extracted at build time from the tree's own `main.c`.

## The acceptance obligation (A2.D6): T-DIFF found NO divergence

400 seeds × 3,000 operations, both images (base contiguous on even seeds, `dio_frag.img` on odd seeds, DISKB and DISKC cut into extents of 1–32 sectors by raw FAT edits so that runs split and failures are partial), the real storage unit, the real machine layer for insert and eject, the real phase (the machine's frame count rewound by /KBRST). **2,284,688 boundaries compared; every device write (boundary, LBA, count, FNV of the bytes, ok/FAIL), load, printed line, governor re-anchor, and at every change the inserted flag, selected name, the seven counters and the card digest, equal on both sides; the final card images equal; the 160-boundary epilogues left the card equal to the medium on both sides; no sector outside the files' LBAs changed (G6).** Coverage (all non-zero, HEAD side): boundaries 2,287,513; commits 148,481; device writes refused 517,655, accepted 686,274; retries that wrote 1,251; refused swaps 8,991; failed loads 8,967; refused inserts 7,929; refused ejects 5,463; swaps with unpublished edits at the eject 20,484; swaps done 38,454; edit_and_restore 39,191 (8,147 while a failed run was pending: the C2 corner); restorations to the card's content 10,568 (5,807 while a failure was outstanding: the C1 corner); partial failures 618; fragmented runs split 9,649; stops with sectors pending 210; /KBRST 12,024. T-DIFF-C (both corners, constructed): the two sides equal, HEAD's own results as expected. Log `logs/r0525_test_disk_io_diff.log`; five minutes on four cores.

No divergence, so nothing returns to Gate 1/2.

## Results (build `build-r0525`, Release; logs in `logs/r0525_*`)

| item | result |
|---|---|
| `test_disk_io` (T-U1–U10, T-G1–G8 except G6, which is T-DIFF's) | **214 checks, 0 failed** |
| `test_disk_io_diff` | seeds 1..400, as above; the `verify` step runs 1..100 (568,304 boundaries, coverage enforced, 0 divergences) |
| `test_refexport_m2` / `_head` | **53 / 11 checks, 0 failed.** The HEAD copy: E lines and log identical to the fixed exporter's (silent), F lines differ from the one-insert run, first differing barrier at frame 191 vpos 109 (new build); the fixed exporter refuses the short read, equals the one-insert run's F lines; T-M2b/e identical manifests/barriers/logs to the head copy (T7(b) script, both builds); the machine-layer pending-track case and the refused read pass on the fixed build and show the defect on the head copy |
| the check on the real tree | 15 rows `[PASS]` |
| `mutate_disk_observation.sh` | **62 of 62 mutants (D01–D62) and 8 of 8 (QD1–QD8) killed**, controls N1–N6 as required (`r0525_disk_observation_mutations.log`) |
| R0524's runner, unedited, against the extended check | **59/59 + 17/17 = 76 killed**, controls as required (`r0525_r0524_runner_unedited.log`) |
| `mutate_disk_io.sh` (T-V) | **21 of 21 variants killed** (`r0525_disk_io_variants.log`, kill table at its end); first run 20 of 21: see deviation 5 |
| the five stand-in suites + `test_input_halves`, R0521/R0522 suites, `test_refexport` | `test_input_port` 41, `test_hal_boundary` 49, `test_exporter_record` 38, `test_board_hash` 34 (T7(b)'s pins), `test_board_method` 31, `test_input_halves` 26, `test_complete_hash` 46, `test_refexport` 20: all pass, **unedited** |
| storage suites | `test_storage_rpi4`, `test_storage_runs`, `test_writeback_span`, `test_write_sectors` pass unedited; `check_fatfs_call_sites`, `check_r0463_line_spelling`, `check_storage_confinement`, `check_no_dynamic_allocation`, the five port-side checks, `check_board_hash`, `check_input_boundary`, `check_hash_coverage` pass |
| golden reproduction | State of the Art, 12,800 fields, `refexport` (Reference build) and `refexport_new`, the fixed exporter: **12,800 F lines identical to `golden/state_of_the_art/manifest.txt` in both** (`r0525_sota_golden.log`); no golden, pin or frozen test changed |
| `verify` | exit 0, **30,219 `[PASS]` lines (30,404 lines containing PASS, the count R0522 and R0524 reported), 0 `[FAIL]`** (`r0525_verify.log`) |
| `ctest` | **201 of 201 pass**, including the full 400-seed `disk_io_diff` (328 s) (`r0525_ctest.log`) |
| board images (cross, `-dirty`) | `r0525-bench` and `r0525-hash` build; the boot check **40 PASS / 0 FAIL** on each (`r0525_bootcheck_*.log`); no `rpo_disk_drain_cb` or `g_rpo_medium` symbol in either; 6 pre-existing warnings, none new |
| `.bss`, `_stack_top` | bench **4,480,376** bytes, `0x5a2e60`; hash **5,007,480** bytes, `0x628ea0`; bounds 8,388,608 and `0x10000000` (the hash image at 59.7 % of the first, 2.4 % of the second); `g_disk_io` is 1,816,440 bytes; R0524's images were 3,564,904 / 4,089,640 |

## Deviations (the ADR governs; none changes A2's text or an observation)

1. **`.bss` figures** are 272 (bench) and 2,640 (hash) bytes above A2.D2's predicted 4,480,104 / 5,004,840 (the unit's scalars and the images' own layout; the symbol table shows `g_disk_io` replacing the 901,120-byte shadow and the 32-byte view and ten counter words). Inside the bounds; A2 said the figures would be re-read from R0525's images, and they are. Not a Gate 1 matter.
2. **The first differing barrier** of the HEAD copy against the fixed exporter is record 59,702, line index 59,703, frame 191, vpos 109; Gate 0's "59,701" is the same place counted differently. T-M2 asserts frame and vpos.
3. **T-M2c's numbering.** The first script insert loads into `medium2` in HEAD's exporter as well (the held buffer is `medium`), so the defect shows at the **second** script insert; the test builds its pending track on the held `medium2` and asserts the decode lands in the outgoing buffer (fixed) or in the freshly loaded file (head copy). The spec's "third insert" is this release's second; the fixed build then does a third (ping-pong back to `medium2`).
4. **T-M2a** does not assert that the fixed exporter's *barriers* equal the one-insert run's: the barrier stream records the refused event itself and differs at the event's field (frame 19) in **both** exporters. What it asserts is the F lines (equal), the silent E/log identity of the head copy, and the head copy's later divergence.
5. **T-V's V6 survived the first run** ("`insert` does not zero `pub_gen` / `load` does not zero `card_gen`"): with the card image deciding (C1) the generations are only an index, and a stale generation costs one scan that settles an equal-content candidate, so no black-box trace differs. It is killed by the I3 white-box checks now in T-U5 (after a swap that follows commits, `card_gen` and `pub_gen` are zero again); T-U2 only saw the arrays at their first, already-zero state.
6. **T-DIFF's schedule** has additions the spec did not list: refused-eject and refused-insert one-shot injections at the machine API, whole-card/dying/single-LBA failures, the fragmented DISKB/DISKC (raw FAT edits in `make_disk_io_images.sh`, since R0463's `frag.img` fragments only SYNTH1), and seed-dependent power-cut tails so that "stops with sectors pending" occur. A small run (< 100 seeds) does not enforce the coverage rule.
7. **`verify` runs T-DIFF on seeds 1..100** (about 80 s); the 400-seed run is the ctest `disk_io_diff` and the Gate 4 record. T-V is not in `verify`, as specified.
8. Two echo lines of the `verify` target first broke the shell (a parenthesis, then an apostrophe: CMake does not quote them); reworded. A stale comment at `main.c:2152` still names `ks_write_through` (history, in a comment; left).

## Bugs found

None in the unit, the driver or the exporter fix: T-DIFF's 2.28 M boundaries and T-G/T-U found no defect. Findings in the tests' own first drafts (all fixed before any pass was recorded): fake-card op indices mixed with write counts (loads are logged too), the D49 order test using a global regex position, `refexport.c` setting `_POSIX_C_SOURCE` itself (so the exporter is included first), and T-M2a's wrong barrier claim (deviation 4). The check and the runners found three of the check's own faults while being built (R9's stateful `/g` match, the boot-image script needing the frozen guest's `.sha256` in the scratch tree, the runner's tool path).

## For Gate 4

The cost numbers (spec §7 item 9), the committed-tree images, the acceptance run on the three titles and the sitting are Gate 4's. The `[BM] insert_us` of the hash image now spans the seeding copy (A2.D9), unmeasured on the host.
