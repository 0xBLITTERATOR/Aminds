# R0563 — Gate 3 record (2026-11-18): ADR-0023 Amendment A2, convention CC-41, in both trees

**Model in force: Opus 5.5** (`claude-opus-5-5`), run as the `gate-new-mechanism-implementation` subagent on the coordinator's brief; his R7 (a) puts Gate 3 on Opus (the release's rule 14 deviation from the Sonnet default, recorded in the Release Document). **Effort:** `~/.claude/settings.json` reads `modelSettings.claude-opus-5-5.effortLevel: "high"`; the repository's `.claude/settings.json` has no model key; no per-invocation override was visible; no fallback observed.

**Bounds:** ADR-0023 Amendment A2 as ratified (`docs/gate1/amendments_draft_rev2.md`, now appended to `docs/adr/0023-interrupt-backbone.md`), the specification `docs/gate1/spec_rev2.md`, the blind review `docs/gate2_blind_review_1.md`. **Branch** `r0563-gate3` from `main` `5d9acd2b`, worktree `/home/francesco/aminds-build/r0563-gate3-wt`. Build trees `/home/francesco/aminds-build/r0563-g3-*`, TMPDIR `/home/francesco/aminds-build/tmp`. The ROM and the ADFs were read in place; no ROM, ADF or frame byte is in the repository. **Nothing was done on the board**: Bare-Metal Target Validation is Francesco's alone.

## 1. Commits

| commit | what |
|---|---|
| `34de580c` | (0) the ratification's document edits: A2 appended to ADR-0023 (status RATIFIED 2026-11-18, his words, the revision history kept, his decisions listed); A2.6's annotations (ADR-0013 D2, D3's list and its A1 annotation, the two Future-implications bullets; ADR-0015 D10's banner and its accuracy list; ADR-0023 F-10 and Future implications; ADR-0024 D7 and its A1 item); the H-7 rows (`CORRECTNESS_CAMPAIGN_STATE.md`, `MACHINE_TIMING_MILESTONE_STATE.md` row and registration line, and closed history `CUSTOM_CHIPSET_` / `HISTORICAL_BOOT_MILESTONE_STATE.md`); A2.7's six rows in `PLATFORM_INPUT_MILESTONE_STATE.md`. A2.6 item 9 needed no edit: Gate 0 had already fixed the Release Document's sentence (its line 40). |
| `4e5667f6` | (1) the test first, `tests/host/test_ipl_write_latency.c`, and its fail-first evidence |
| `fd7ba175` | (2) the rule in both trees, the Reference patch, the amended tests, the guards and the pins (tag `frozen-reference-r0563`, local) |
| `25f639cb` | (3) `golden/` regenerated, revertible alone |
| `ea5c08f0` | (4) the barrier-hash pins, only after the Oracle passed; evidence; the mutant runner's fix |
| `7ce57431` | (5) the image recipe builds F on all five titles (the images' commit) |
| (this commit) | the record, the run sheet, the remaining evidence, the Release Document's status |

## 2. Tests first (`docs/gate3/evidence/tests_first_{new,ref}.txt`)

`test_ipl_write_latency.c` is ONE SOURCE BUILT TWICE (`aminds_machine`; `aminds_reference` with `R0563_TREE_REFERENCE`). On the unchanged trees (`5d9acd2b`'s libraries; the fail-first build defines `R0563_BASE_STUB`, which presents the unchanged rule: every sample sees the eager level, the new fields read 0): **95 checks, 31 FAIL, the same 31 in each tree**: T1, T2, T3, T4, T5, T6, T7's chipset half, T8, T9, T10 (all eight offsets and the non-vacuity check), T11, T13 (unit and machine forms), T-EQ. **Passing before, as the spec marks them regression guards:** T7's bus half, T12, T14. After the change: **101 checks, 0 failures in each tree, byte-identical output** (the count grew by six: two added checks, written after two test-authoring bugs, section 9, and T-EQ's purity check).

## 3. The rule, both trees (spec 2.1-2.7)

The same edit script was applied to the Reference's base sequence and to `src/`/`include/`:
- `am_chipset.h`: `AM_CHIPSET_IPL_WRITE_LATENCY_CCK 3u` with its convention note (CC-41, R-IPL-LAT); seven fields (`ipl_clock`, `ipl_hold_until`, `ipl_poll_cck`, `ipl_wr_req_mask`, `ipl_wr_req_old`, `ipl_wr_ena_mask`, `ipl_wr_ena_old`) - in the Reference after `den_dl` (the last member), in the new machine after `clx_merged` and before R0559's two fields (N-1); `am_chipset_ipl_at` and `am_chipset_ipl_polled` declared; `am_chipset_ipl`'s header reworded (N-6).
- `am_chipset.c`: `derive_ipl` split into `ipl_level_of` + `derive_ipl`; `ipl_note_write` (the spec's code exactly: merge, a window retired only when `ipl_hold_until <= ipl_poll_cck`); the three note sites (the SET/CLR tail after R0530's PORTS/EXTER re-assert and before `derive_ipl`; the direct-mode AUDxDAT entry); `wr_before` read just before the store; `ipl_clock = timing->cck` as the tick's first statement after its argument checks; the reset zeroes the seven.
- `am_bus.c`: `cpu_req_cck = bus->timing->cck` right after `settle_debt` in `am_bus_cpu_cycle` (before any wait, all three classes); `am_bus_reset` zeroes both fields (N-2). `am_bus.h`: the two `uint64_t` after `external_ipl`; the trace comment's H-7 note.
- `am_machine.c`: the poll's sample `(cpu_req_end == timing.cck) ? cpu_req_cck : timing.cck`, then `am_chipset_ipl_at`, its status checked, then `am_chipset_ipl_polled` (read before record, M14), its status checked too (unreachable after the read; the project's no-silent-failure rule, where the prototype cast it to void); the step-end stamp at the two executed-step returns; the poll's comment replaced (A2 and CC-41 named). `am_machine.h`: the H-7 sentence replaced.
- **The new machine only:** the barrier hash names the nine fields (group 1 the bus's two beside `external_ipl`; group 3 the seven beside `cs->ipl`). **`ipl_clock` is HASHED, not excluded** (spec 3.1 left the choice to Gate 3): it equals `timing.cck` at every barrier (T14), so hashing it costs nothing and needs no exclusion argument. `check_hash_coverage.sh`: PASS.
- **Structural checks** (`tests/host/check_ipl_text.sh`, ctest `ipl_write_latency_text`, verify): the four functions' bodies are equal in both trees, the constant, exactly three note sites in their places, the stamp first in the tick, one read and one record in the poll in that order, the stamp immediately before each return, the only `am_bus_elapse` in `am_machine.c` the stopped branch's (N-4). 26 PASS.

## 4. The Reference (base plus patch, ADR-0023 A1)

- `reference/corrections/R0563_register_write_latency.patch`, sha256 **`6411b260a8b6c8cb825f1acb2d286aafc1be359076085d6aad5eca7ed77bbbf8`**, six files (`src/machine/am_chipset.c`, `am_bus.c`, `am_machine.c`; `include/aminds/am_chipset.h`, `am_bus.h`, `am_machine.h`), **22 hunks**, cut against `8aa205e5` plus the six earlier corrections (applied with `patch -p1 --fuzz=0`; the result equals `reference/` before the edit) by applying the same edit script and `git diff --no-index`.
- Strict application: `git apply --check` then `git apply` on that sequence; GNU `patch --fuzz=0`, no `.orig`/`.rej`. **It does not apply to the named commit alone**: two hunks change lines R0530 (the re-assert) and R0551 (`den_dl`) introduced, like R0556's.
- `MANIFEST.sha256` regenerated (35 files); README row added; `check_reference_frozen.sh`: **"plus 7 correction(s) ... (35 listed files)"**.
- **T-REFGUARD** (`tests/host/check_reference_correction_r0563.sh`, new, in verify): 19 PASS (every tamper fails; strict application refused on an altered context line; the control accepted; GNU patch reproduces the Reference; refused by the named commit alone). The R0531, R0549, R0551, R0556 and R0557 guards amended where they live: they count seven, and each "base + patches" fact applies R0563's patch too (18, 19, 20, 20, 20 PASS).
- **Tag `frozen-reference-r0563`**, annotated, on `fd7ba175` (the code commit, as R0556's and R0557's tags sit on theirs): **created locally, not pushed**.
- Sizes of the Reference: `am_machine_t` 1,333,176 -> 1,333,224; `am_chipset_t` 9,368 -> 9,400. (R-REF-IMG-SIZE's stale assertion, already broken since R0551, is one figure further off: section 11.)

## 5. Sizes and pins (G2 C-4; compiler figures, host gcc 14.2, both configurations; the board compiler's by the image build)

| | before | after |
|---|---|---|
| `am_machine_t` OFF | 1,486,048 | **1,486,096 (+48)** |
| `am_machine_t` AM_CORES | 5,060,736 | **5,060,736 (unchanged; the board's `g_machine` is 5,060,736 in every image)** |
| `am_chipset_t` | 568 | 600 (`ipl_clock` @560, the masks @584, `aud_lazy_debt` @592) |
| `am_bus_t` OFF / CORES | 200 / 528 | 216 / 544 (`cpu_req_cck` @32) |

Moved: `src/hal/rpi4/main.c` (the OFF assertion and its history paragraph), `src/hal/rpi4/mmu.h` (annotated), `tests/machine/test_disk_drive.c` (two OFF pins; the AM_CORES branches unchanged), `tests/check_cores_default.sh` CD4, `tools/check_rpi4_boot_image.sh` (the bound), R0543's `mutate_default_flip.sh` (CD4-script, CD6-growth-dropped) and **R0532's `mutate_tier_check.sh` (the spec's list did not name it; found by grep)**. The two HAL files are held by R0542's frozen view: a **ninth layer** (`R0563_DECLARED` in `tests/r0542_frozen_view.py`, declared hunks in `tests/host/declared/src__hal__rpi4__{main.c,mmu.h}.patch`), and R0543's and R0536's mutant runners copy R0563's declared directory. CS7 (`off_preprocessed_identity.sh`) holds the six machine files' OFF-visible changes with R0563's declared hunks, cut against `09558f1d` plus every earlier declared hunk by the same edit script: PASS. B12 (`check_smp_barrier.sh`): the machine's `am_chipset.c`/`.h`, the Reference's `am_chipset.c`/`.h`, manifest and README re-pinned; the Reference's `am_bus.c`/`.h`, `am_machine.c`/`.h` and the seventh patch added: 19 rules, 0 failed. R0540's `reference_identity.out` regenerated (`patches=...,6411b260`); RB1-RB12 PASS. `check_cores_default.sh`: every rule holds. `check_audio_lazy_structure.sh` (d): the four new comparison/copy sites of the new test listed (REF, REF, W(i), C).

## 6. Older tests (amended where they live; the whole ctest)

- **`tests/machine/test_machine_interrupts.c`: the 9 checks Gate 1 measured, exactly.** The soft-interrupt chain: one NOP runs before the entry (the harness's INTREQ write and INTREQR read are bus cycles at the step's end CCK, inside the window at the next boundary's sample). The connector chain: **two** NOPs before the connector is driven (with the connector driven at once the first poll would read 0 | 5 and take level 5; one NOP is not enough because its own request is still inside the two writes' merged window). Every other assertion unchanged; annotated in the project's form.
- **G2 C-3:** the bus's two fields added to every test-side `machine_state_equal` that compares `external_ipl` - 14 files under `tests/machine/` and R0530's `r0530_common.h` (15; the union with the reviewer's wider predicate adds four helpers, `test_audio_sink.c`, `test_blitter.c`, `test_denise_playfield.c`, `test_denise_sprites.c`, that compare no bus field at all, so the predicate does not apply to them).
- `test_machine_boundary_poll.c`: the two H-7 sentences gain "for chipset events" (A2.6 item 8); checks untouched.
- `test_copper.c:1571` and `test_agnus_skeleton.c:910` pass unamended, as Gate 1 predicted (the step-end stamp).
- **The barrier-hash pins** (C-5; regenerated in `ea5c08f0`, after the Oracle): R0559's `r0559_copper_barriers.golden`, R0562's `r0562_barrier_chain.golden` (all seven lines; barrier counts unchanged; the F-line digests move only for Capricorn One at 400 fields and Workbench 1.3 at 1,500, as the goldens do), **R0522's T7(b) AMBAR2 pin** `f3708bed...` -> `04f939eb...` (manifest unchanged) and **R0526's T-REENTRY bars= pin** (new `ref/reentry_r0563.txt`) - the last two not in the spec's list, found by ctest. The goldens' `machine` line moved with them (section 7).
- **The whole ctest** (`r0563-g3-host`, 346 entries, 335 run, 11 disabled by configuration): 13 failed on the first run. Classified: 1 amended (`machine_interrupts`), 1 fixed (`r0559_audio_lazy_structure`, the table), 7 barrier pins (`denise_reentry`, `board_hash`, `r0559_audio_copper`, `r0562a_chain`, `r0562a_diff_*` x3) - all 7 PASS after re-pinning; **3 environmental**: `cores_mutants` and `r0542_bf_e2e` **hit ENOSPC** (the shared disk filled during the run, `tar: ... Spazio esaurito`, harness status 41 = the capture's write failed; **recorded as ENOSPC, not as test results**), `cores_wake_lat` a host timing measure on a loaded host; `cores_mutants` PASSES on re-run; `r0542_bf_e2e`'s re-run was REFUSED by a stale build identity (the exporters re-linked after a commit; R0557 recorded the same artefact) - `verify` on a clean clone decides both; **1 pre-existing**, `smp_barrier_unit` T10/T11 (the board-capture grammar's host-threading timing; R0557 recorded it failing identically on R0555's tree). The aminds_reference-linked targets are all in this ctest (N-8): `ipl_write_latency_ref`, `irq_level/chain/copper_ref`, `lost_*_ref`, `idle_claim_ref`, `scroll_delayed_load_ref`, `spooky_pictures_ref`, `sprite_ctrl_line_ref`, the exporters: PASS.
- **R0530's three tests** (`irq_level`, `irq_chain`, `irq_copper`, both trees) and **R0559's `test_audio_lazy_diff`** pass.

## 7. The goldens (README step 6; `tests/host/goldens_r0563.sh`; `docs/gate3/evidence/goldens_*`)

The corrected Reference's `refexport`, each title's own `--title`, `--stages` and length, `--commit fd7ba175`:
- **the changed F lines are EXACTLY Gate 1's 70, byte for byte**: Workbench 1.3 68 (fields 453-454 ... 3141-3142, audio hash and sample count), Capricorn One 1 (field 219), State of the Art 1 (field 4008);
- **END totals** `afad6b6db3edfa06`, `c2ef45e269d68d29`, `6bbc51705a9f06ba` (from `ab299a34...`, `26f31b66...`, `a0440995...`);
- every S line and every other header line equal, the `machine` line `fd7ba175`. `golden/*/manifest.txt` changes in 76 lines (70 F, 3 END, 3 machine).
- `profile_host.txt` **not** regenerated: host times, compared by nothing; the host was loaded (R0557 regenerated them on an idle host).

## 8. The Oracle at epsilon = 0 (`tests/host/oracle_r0563.sh`; `docs/gate3/evidence/oracle_serial.txt`)

Serial machine (`refexport_new`) against the corrected Reference (`refexport`): **R0563 ORACLE: PASS** - `oracle frames` and `oracle audio` VERDICT PASS, 0 rows and 0 samples differing, the F lines equal, on **State of the Art** (12,800; 14,164,800 samples), **Capricorn One** (12,000), **Workbench 1.3** (6,000), each also equal to the regenerated golden with END equal, **Spooky Town** (18,500; 20,472,562 samples) and **Eon disk A** (5,700; 6,307,762 samples; every field's pixels, so the wolf head's frames of 5580-5640 included).

**The cores schedule** (R0555's `oracle_r0555.sh`, the standing form R0557 used; one title at a time for the disk, `docs/gate3/evidence/oracle_cores_r0555_*.txt`): **"ORACLE R0555: epsilon = 0 ... every check holds" on all four titles** - Workbench 1.3, Capricorn One, State of the Art, Spooky Town (26 PASS each for the last three, 31 for the first, 0 FAIL), with the host-only `rcm` FINDING every run (exit 5, R0557's same reading): the cores runs' barriers, rows and audio byte-equal prefixes of the serial run's, F/S/END lines equal, frames and audio against the corrected Reference VERDICT PASS, ww = mw = 0, the /KBRST case and T-EXP-EV.

**The C-9 differential** (`tests/host/run_ipl_diff.sh`, ctest `ipl_write_latency_diff`, verify): the two trees' per-step traces byte-identical on T1, T2, T3, T6, T8, T13 (93,191 steps) and three random register programs of 150,000 steps each (CPU writes of INTREQ/INTENA/AUD0DAT with random SET/CLR bits, STOP, EXG, NOP; a Copper list of INTREQ/INTENA MOVEs; handlers that clear and RTE); RND1 not vacuous (425 steps ending with a window open, 103 handler entries).

**Finding (not judged here): Spooky Town's PC output changes.** Against R0559 F1's recorded Reference run (`r0559-f1-runs/oracle/ref.spooky.manifest`, the Reference through R0557, same ROM and ADF), **322 of 18,500 F lines differ**: 321 audio hashes (142 of them sample-count splits; the total sample count is equal, 20,472,562) and **one frame, field 10608** (about t = 212 s; the last field of a scene before a blank screen, whose hash is unchanged). END `d5eddf61...` -> `3b92cdef...`. Spooky Town has no golden and Gate 1 did not inspect it; the spec's stop rule (6.3) is about the goldens and holds. Reported so that the board row reads it and so that Francesco decides whether it needs the Gate 0 kind of inspection. **Inspected afterwards at the coordinator's request: section 18** (every difference traces to CC-41; the first is Kickstart's own INTENA case at field 105).

## 9. Test-authoring and runner bugs found and fixed (recorded, not smoothed)

1. **T1's t_w** was first read as `ipl_clock` after the writing step: by then the stamp has moved to the step's end CCK (46, the window ending at 45). Fixed: t_w is the write's transfer CCK from the bus trace (42); the check `ipl_hold_until == t_w + 3` then holds.
2. **T13's machine form** first placed the CPU's move relative to each offset's own Copper write, so the sweep never moved the two writes against each other (0 offsets reached). Fixed: the move is placed at a fixed CCK against offset 0's Copper write. After the fix: 2 offsets with the Copper write between the CPU write and the poll, 1 of them at >= the CPU write + 3 (the G2 C-1 case: CPU write 9147, Copper write 9150, poll 9151): no entry at the writing instruction's boundary.
3. **The random trace programs** were first nearly inert (one interrupt entry in 20,000 steps: a STOP with INTEN cleared stalled them). Made livelier (STOP preceded by an enable; mostly SET writes from the Copper; 150,000 steps).
4. **`goldens_r0563.sh`'s first run** compared each title's F count with the first loop's last value (12,800): two false FAILs; the substantive checks passed on that run. Fixed.
5. **The mutant runner's first run** recompiled changed `.c` files only, so the header mutants M1 (L = 2) and M2 (L = 4) were never compiled in and "survived". Fixed (a changed header recompiles its tree); both are killed. Evidence of the first run kept: `docs/gate3/evidence/mutants_run1_runner_bug.txt`.

## 10. Mutants (`tests/host/mutate_ipl_write_latency.sh`; `docs/gate3/evidence/mutants_final.txt`)

**R0563 MUTANTS: PASS.** M0 passes in both trees; **all 14 mutants are killed in both trees** (M10 withdrawn with `cpu_req_valid`, G2 C-8 (d)):

| mutant | killed by (measured, identical in both trees) |
|---|---|
| M1 L = 2 | T1 T2 T3 T5 T6 T7 T8 T9 T10 T11 T13 |
| M2 L = 4 | T3 T5 T6 T7 T8 T9 T10 T13 |
| M3 rises only | T2 T6 |
| M4 the sample is the poll's CCK | T1 T2 T10 T11 T13 |
| M5 AUDxDAT not noted | T11 |
| M6 the Copper path not noted | T10 T13 |
| M7 one old-level slot (the research candidate) | T4 |
| M8 the window survives reset | T7 |
| M9 the stamp not consulted | T3 T12 |
| M11 a level-changed test | **T5** (the spec named T8, T4; neither kills it: both writes there change the level, so the mutant notes them too; T5's enable written with no pending bit changes no level and is the case that separates) |
| M12 `am_chipset_ipl_at` stores | T-EQ (the purity check: no byte of the chipset changes across three reads) |
| M13 revision 1's clock retire | T13 |
| M14 the record before the read | T1 T2 T10 T11 T13 |
| M15 `ipl_clock` not stamped | T1 T2 T3 T8 T10 T11 T13 T14 |

## 11. Counts Gate 3 owed (G2 C-1, C-2; `docs/gate3/evidence/counters.txt`, `counters_instrumentation.diff.txt`)

A scratch instrumented copy of the corrected Reference (counters only, never committed; its F lines equal the uninstrumented Reference's on the three titles):

| title | level-bit-changing writes | merges in an open window | **replaced while unpolled (C-1)** | level-changing Copper writes | **Copper writes after the sample, before the boundary (C-2)** | polls where the hold changed the level |
|---|---:|---:|---:|---:|---:|---:|
| Workbench 1.3 | 117,981 | 0 | **0** | 0 | **0** | 46,652 |
| Capricorn One | 38,281 | 0 | **0** | 0 | **0** | 37,362 |
| State of the Art | 36,290 | 0 | **0** | 0 | **0** | 30,178 |
| Eon (0-5,700) | 58,375 | 0 | **0** | 0 | **0** | 43,781 |

The three titles' figures equal Gate 1's (`prototype_counters.txt`). Eon's 58,375 against Gate 1's 58,322: Gate 1's figure came from a different driver (the research tool's loop to field 5700); the counts here are refexport's 5,700 fields. No title of the set writes INTREQ/INTENA from the Copper, so R-IPL-OVERLAP and R-IPL-REQPOINT's Copper case are not exercised by the acceptance set or Eon (T10 and T13 cover them).

## 12. Eon's host check (`tests/host/eon_script_check.{c,sh}`; `docs/gate3/evidence/eon_host_check.txt`)

**R0563 EON: PASS.** Both trees print the same, byte for byte. The scene switches are the spec's nine rows: 447/0/-6, 1197/743/0, **1664/1200/late 9**, 2312, 3055, 3798, 4170 (late 0), **4913/4458/late 0** (the wolf part on time), 5656/5201/0. The main loop's head `$C033A2` is reached in every one of fields 4400-4409. **The unchanged machine** (5d9acd2b, the same tool): 1686/late 31, **5052/4458/4597 late 139**, the loop head in every other field - exactly the spec's base figures. The pictures of the wolf head are covered by the Oracle's pixel equality between the two trees (section 8); no frame was written to disk or looked at by me in this Gate - the research's look stands (EW section 7); the board row is Francesco's eye.

## 13. Host speed (G2 C-10; `docs/gate3/evidence/speed_ab.txt`)

R0559 Gate 0's instrument (`bench_bus.c`, one stale field read replaced by the accessor; `ab.sh` interleaved A/B, `taskset -c 3`, ms per field; base = `5d9acd2b`'s library, r0563 = this branch's). **The host was not idle**: R0564's Gate 3 verify and Oracle ran beside it (load 3-5 on 4 cores).

| title | base best | R0563 best | **best-of change** | median change | mean change |
|---|---:|---:|---:|---:|---:|
| State of the Art (3,000 fields, x5) | 3.3403 | 3.3352 | -0.15 % | -2.55 % | -1.37 % |
| Capricorn One (3,000, x5) | 2.6166 | 2.6021 | -0.55 % | -0.25 % | -0.20 % |
| Workbench 1.3 (2,000, x5) | 3.0670 | 3.1173 | **+1.64 %** | +1.73 % | **+2.30 %** |
| Workbench 1.3 (2,000, x10 more) | 3.0638 | 3.1203 | **+1.84 %** | +1.85 % | **+2.64 %** |
| Spooky Town (6,000, x5) | 4.1758 | 4.1169 | -1.41 % | +0.08 % | -0.08 % |

**Against the spec's threshold** ("a slowdown of more than 2 % on any of the three titles", best of the same number of runs): **every title is under it by the best-of measure; Workbench 1.3 is borderline (+1.6 to +1.8 %) and its MEAN is above it (+2.3 to +2.6 %)**. Read: on the three titles whose guest does the same work under both rules within these lengths (State of the Art, Capricorn One, Spooky Town: end-state digests equal) the cost is nil within the noise, so the rule's own overhead is small; ~~Workbench 1.3's end-state digest differs (its guest runs a different path under the rule), so its +1.8 % is partly the guest's own work.~~ *(Wrong, corrected by the re-run below: the instruction counts differ by 0.00015 %, and at a length where the digests are equal the cost is the same. Fixed, not worked around.)* The board's reading is Spooky Town's rule L (the run sheet's row). Board figure: none.

**The re-run, Workbench 1.3 only** (the coordinator's follow-up (2); `docs/gate3/evidence/speed_ab_wb13_idle.txt`). Same instrument, both libraries rebuilt; 10 interleaved repetitions at 2,000 fields and at 1,000 fields, `taskset -c 3`. **The host was not idle:** R0564's Gate 3 verify ran throughout. After the 40-minute wait (11:01-11:41) the run went ahead as instructed; the one-minute load was 1.77-2.92 (median 2.73) across the 40 runs.

| Workbench 1.3 | base best / median / mean (ms per field) | R0563 best / median / mean | best | **median** | mean |
|---|---|---|---:|---:|---:|
| 2,000 fields (digests differ) | 3.0569 / 3.0665 / 3.0770 | 3.0214 / 3.1179 / 3.1290 | -1.16 % | **+1.68 %** | +1.69 % |
| 1,000 fields (**digests equal**) | 2.5750 / 2.6734 / 2.6861 | 2.7145 / 2.7214 / 2.7442 | +5.42 % | **+1.80 %** | +2.16 % |

- **Each best-of is set by one outlier:** 3.0214 (R0563, repetition 10) and 2.5750 (base, repetition 10). Without them, 9 of 10 R0563 runs at 2,000 fields lie at 3.1156-3.1240 and 9 of 10 base runs at 3.0569-3.0752 (one base outlier at 3.1786). On this loaded host the best-of criterion is unstable; the median is the stable figure, **+1.7 to +1.8 %**.
- **How much is the guest's different path: none measurable.** The instruction counts differ by -154 of 105,763,694 at 2,000 fields (-0.00015 %) and by +344 of 49,405,825 at 1,000 fields (+0.0007 %). The longest length found with equal end-state digests is 1,000 fields (scan: equal at 25-200, 452 and 1,000; different at 300 and 2,000). Equal digests do not mean equal paths (the step counts differ there too), but the cost at 1,000 fields (+1.80 %) is the same as at 2,000 (+1.68 %). **The difference is the rule's own host cost per instruction: about 1 ns more per instruction** (median 58.98 against 57.98 ns at 2,000 fields; 55.07 against 54.09 at 1,000), the sample-point stamp and the window check on every step.
- **Why Workbench 1.3 shows it and the others do not (an inference, not measured per title):** it runs the most instructions per field: 52,881, against State of the Art 9,455, Capricorn One 9,847 and Spooky Town 31,611. A cost of about 1 ns per instruction predicts +0.3 %, +0.4 % and +0.7 % for those three, inside the first run's noise, which is what was read there.
- **Against the spec's threshold (more than 2 %, best of the same number of runs):** by its letter, +5.42 % at 1,000 fields and -1.16 % at 2,000, each set by one outlier run on a loaded host. By the median, +1.7 to +1.8 %, under it. The threshold's reading stays with the main session and Francesco.

## 14. The board images (`tests/target/build_r0563_images.sh`, `r0563_images.txt`, `build_r0563_images.out`, `SHA256SUMS.txt`)

From a clean clone of **`7ce57431`** (code identical to `fd7ba175`): **R0563 IMAGES: ALL CHECKS PASS** - F x5 (the shipped configuration: cores on, the flip on core 2, the cut; Eon disk A, Spooky Town, State of the Art, Capricorn One, Workbench 1.3) and H x3 (board-hash with cores, `board-hash=on id=7ce574313d18`; State of the Art, Capricorn One, Workbench 1.3); every image's configure lines, name, disk and `tools/check_rpi4_boot_image.sh` (41 PASS each; `.bss` 10,064,112 bytes, `g_machine` 5,060,736 in the F images); `build-r0563-cmp`'s `refexport_new --version` is the images' identity. In `/home/francesco/aminds-build/r0563-images/` as `kernel8-r0563-{f-eon,f-spooky,f-sota,f-capricorn,f-wb13,h-sota,h-capricorn,h-wb13}.img` with `SHA256SUMS` (`sha256sum -c` OK). **Nothing is in `/home/francesco/aminds-target-images/`.** The R0559 loop-split check (`r0559_audio_loop_split`, the board compiler's own record at the LTO link) PASSES on R0563's code in ctest. The F Workbench 1.3 image is the configuration that would ship (R0559's `build_shipped_r0559.sh` recipe, F arm).

**The run sheet:** `docs/gate3/run_sheet.md` (Italian; the table first, columns kernel / nome log / esito da verificare). **The standing skip rule removes no row**: every title's PC pictures or sound changed (Eon by design; Workbench 1.3 68 fields of audio; Capricorn One field 219; State of the Art field 4008; Spooky Town 322 fields), and Spooky Town's row carries rule L besides.

## 15. verify on a clean clone (`docs/gate3/evidence/verify_attempt1_summary.txt`, `verify_summary.txt`)

`git clone --no-hardlinks` of **`7ce57431`** (later commits change documents only), detached, clean; `cmake -DCMAKE_BUILD_TYPE=Release`, `cmake --build build-verify -j3 --target verify`, TMPDIR outside the clone.
- **Attempt 1: VERIFY_EXIT=2**, stopped at command 590 of 746, **R0541 T-WAKE-LAT** (the wake protocol's host latency: p50 84 ns, **p90 1,298,382 ns** against 550 ns), while **my own** cores-Oracle runs, pinned to the same CPUs 0 and 1, and R0564's work ran beside it. 32,635 `[PASS]`, one line beginning `[FAIL]` (that one). A host timing measure under contention I caused, not the rule.
- **Attempt 2** (the same clone and build, nothing of mine beside it): **VERIFY_EXIT=0**, **33,807 `[PASS]`, 48,369 lines, 0 lines beginning `[FAIL]`** (log sha256 begins `a6dd19b67f56f554`, not committed). T-WAKE-LAT passed; `r0542_bf_e2e` and `cores_mutants` (ENOSPC and a stale identity in the first ctest) passed; `check_reference_frozen` "plus 7 correction(s)"; R0563's test in both trees, T-DIFF, T-TEXT and T-REFGUARD; the barrier pins; CS7; B12.

## 16. Deviations, each recorded

1. **ENOSPC during the first ctest** (the shared disk filled while R0564's Gate 3 ran beside this one): `cores_mutants` and `r0542_bf_e2e` failed on write errors - recorded as ENOSPC, not as test results. I deleted only my own scratch (`tmp/r0563g3-dry`, `tmp/r0563-cs7`, `tmp/r0563-hal`, `tmp/r0563-refpatch`, `r0563-g3-base-src`, later `r0563-g3-count`, `r0563-g3-gold*`, `r0563-g3-oracle`, `tmp/r0563-t7b`); the coordinator freed 12 GB of other, frozen work. Because of the space, the cores Oracle ran one title at a time, Workbench 1.3 first.
2. **A kill by command-line pattern** (`pgrep -f "build_r0563_images.sh ea5c08f0"` then `kill`), to stop my first image build when I added the two F images: it matched the image build's processes and **also the tool's own shell** (exit 144). Every match was mine (the pattern was that build's unique command line); the processes that remained were another session's `verify`, untouched. No `pkill`; later stops none.
3. **The poll checks `am_chipset_ipl_polled`'s status** where the spec's pseudo-code casts it to void (section 3): no behavioural difference (unreachable), the repository's no-silent-failure rule.
4. **M11's killer is T5, not T8/T4** (section 10); the spec's attribution was wrong, the mutant is killed.
5. **Pins the spec did not list**, found by grep or ctest: R0532's `mutate_tier_check.sh`, R0522's AMBAR2, R0526's re-entry bars, the lazy-audio table rows, the frozen view's ninth layer and the two mutant runners' declared-directory lists.
6. **`profile_host.txt` not regenerated** (section 7).
7. **The speed reading was taken on a loaded host** (section 13).
8. **verify needed two attempts** (section 15): the first stopped at a host latency test that my own concurrent cores-Oracle run disturbed.

## 17. Open items (for the main session and Francesco)

1. **C-10, Workbench 1.3's host cost** (re-run, section 13): **median +1.68 % (2,000 fields) and +1.80 % (1,000 fields, equal digests)**, about 1 ns more per instruction, none of it attributable to the guest's path (instruction counts equal within 0.001 %). Best-of is unstable on the loaded host: -1.16 % and +5.42 %, each one outlier run. The host was not idle (R0564's verify; load about 2.7). Under 2 % by the median; the threshold's reading is the main session's and Francesco's. The board row is Spooky Town's rule L. *(Was: best-of +1.6/+1.8 %, mean +2.3/+2.6 %, from the first run; the first run's attribution to the guest's path was wrong, section 13.)*
2. (closed by section 18) **Spooky Town's 322 changed F lines** are inspected. The two runs are identical through field 104. The first difference is CC-41's own case in Kickstart (field 105: an INTENA write enabling a pending level-3 interrupt, the entry one instruction and 5 CCK later). Everything after is the same write sequence at drifted times: 0.85 % of the audio samples in 40 runs from t = 25.6 s, and one partly drawn line at field 10608 (a scene switch 28 CCK later). The board row reads it (the run sheet). *(Was: "not inspected by Gate 0/1; his to say whether they need inspection before the freeze", true only until the coordinator decided the inspection himself.)*
3. (closed) The cores Oracle ran on all four titles once the coordinator freed the disk: epsilon = 0 (section 8).
4. **Register rows whose trigger this release meets, not acted on (Smallest Correct Change; the spec does not scope them):** R-DNHIST-REF ("the next release that changes the Reference's chipset layout ... removes the field with the pin change") - R0563 appends seven fields after `den_dl`, so its trigger fires; R-A36-REFCOMMENTS (owner "the next Reference correction"); R-REF-IMG-SIZE (the Reference's size moves again, 1,333,224). For the freeze's register sweep.
5. **The tag `frozen-reference-r0563`** is local; push only when the main session says so.
6. **The board sitting** (`docs/gate3/run_sheet.md`) is Francesco's alone; the images are not in the delivery directory.
7. Gate 4 owes the board; Gate 5 the freeze, the ledger rows (SIMD Paths), CLAUDE.md's item 1 and the residual register's state column ("in the machine from R0563's freeze").

## 18. Spooky Town's changed F lines, inspected (`docs/gate3/evidence/spooky_inspection.txt`, `spooky_trace_instrument.diff.txt`)

The coordinator decided this himself (2026-11-18; not a question for Francesco). It compares two Reference exporters on 18,500 fields: `5d9acd2b`'s, the Reference before CC-41, rebuilt (END `d5eddf61...`, R0559 F1's run reproduced), and this branch's (END `3b92cdef...`). Each wrote its raw audio, a hash of every line and the frames of field 10608 only. A scratch copy of refexport (never committed) logged the CPU's custom-register writes and autovector fetches through the Reference's own bus trace. Nothing but text is committed.

- **(a) Audio: sample values differ, not only the field boundaries.** Both streams have 20,472,562 stereo samples. **174,361 (0.85 %) differ, in 40 runs from field 1278 (t = 25.56 s) to field 12721 (t = 254.42 s).** None is a pure shift of whole samples (tested up to +/-40). 23 runs are short (13-86 samples, under 2 ms), and 15 of them peak at 91 or less (int16). 17 are long (up to 26,692 samples, about 0.5 s; peaks up to 9,003), grouped at t = 152-158 s (12 runs), t = 207-210 s (4) and t = 254 s (1). The 142 count splits are separate (net 0): fields 685 and 686, the first changed F lines, are splits only.
- **(b) Field 10608: one line, partly drawn.** **96 of 284,544 pixels differ, all on line 117, columns 582-677 of 912** (about colour clocks 145-169). They are black in the old frame and dark blues in the new. No line 117 of fields 10604-10612 equals either tree's, and fields 10607 and 10609 are identical in both trees, so it is not a scene change moved by part of a field. On that line the CPU repoints the Copper (COP2LC, COP1LC, COPJMP1) and writes DMACON twice. **The first DMACON write is at colour clock 138 in the old run and 166 in the new, 28 CCK later.** In the new run, about 24 more colour clocks of the old scene are drawn before the line goes dark.
- **(c) The connection to CC-41.** **Fields 0-104 are identical in every CPU bus cycle and instruction boundary. The first difference anywhere is CC-41's own case in Kickstart, field 105:** at $FC1232-$FC124C the ROM writes INTENA ($DFF09A) twice, 22 CCK apart. The second sets the master enable while a level-3 request is pending. The old Reference takes the interrupt at once (IACK at CCK 7,443,315, vector $6C). The corrected one runs one more instruction (IACK at 7,443,320). **No register write moved there: the interrupt entry after the write moved, by one instruction and 5 CCK.** From then on, every field dumped (683-687, 1276-1279, 10604-10609) has the same sequence of custom-register writes and vector fetches in the same order, at drifted times. 1,135 of the first 10,610 fields differ in timing, in the fields dumped by -46 to +45 CCK, through the level-3 and level-6 (CIA-B) entries. **Audio, field 1278:** the level-6 music player's AUDxPER/AUDxVOL writes land 20-21 CCK later. The first changed sample (about CCK 2,431 into the field) follows AUD1PER and AUD1VOL (CCK 2,341 and 2,374 in the old run). Field 1277's same writes moved too, with no sample changed. **Picture, field 10608:** the DMACON switch is 28 CCK later. **Not attributed:** the drift's size at a given point is the accumulation of one-instruction entry delays since field 105, not traced back to individual entries. Nothing in the evidence points to a cause other than CC-41.
- **Errors of mine, corrected before committing:** I first wrote the audio-run classification from memory of the listing (13 short runs at 91 or less, and a wrong grouping of the long runs) and corrected it from the listing. I had also written "the 32 colour registers $DFF180-$DFF1BE" where the trace shows 31 ($DFF182-$DFF1BE), and gave a record-count range for every field where I had seen two.

