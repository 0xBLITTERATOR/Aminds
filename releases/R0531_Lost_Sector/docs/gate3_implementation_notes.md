# R0531 — Gate 3 implementation notes

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Gate Model Policy default, rule 11; effort: the harness default). 2026-10-08. Authority: ADR-0061 Amendment A2 (RATIFIED by Francesco 2026-10-08, "[ra]tifico A2 ad ADR-0061, Q1–Q4 sì"), `specs/lost_sector.md` revision 2. Nothing is committed and **no tag is created** (the orchestrator tags `frozen-reference-r0531` after committing).

## 1. Job 1 — the ratification applied (documents only)

- `docs/adr/0061-drive-and-medium.md`: A2's clean text appended as `## Amendment A2 (R0531) — …` (Status note with his words; A2.D3 recorded as decided; Q1–Q4 as "Decisions of Francesco"; the Gate 2 history left out), and the inline annotations, form `> **[Amendment A2 to ADR-0061 (R0531), RATIFIED by Francesco 2026-10-08.]** …`, at every sentence A2's §Amends lists: the Context bullet on H-DM1's second clause (Amends 5), the hypotheses table's H-DM1 row (2), D5.3's Scope bullet (1), the writes-quiet gloss (6), D7.3's claim (7), and the Register's H-DM1 and seam rows (3, 4).
- `releases/R0531_Lost_Sector/docs/adr_history.md` (new): attempt 1 PASS WITH CONDITIONS C1–C7 on Opus (rule-14 deviation recorded), revision 2, the ratification.
- `R0531_Lost_Sector.md`: Gates row 2 RATIFIED, row 3 running.

## 2. Job 2 — Gate 3

**The fix** (`src/machine/am_drive.c`, `span_inside_run`'s first clause, exactly the hunk of `specs/lost_sector.md` §2; `git diff` equals `docs/gate1_evidence/candidate_src.patch` apart from the hunk heading).

**The Reference, by the ratified procedure.** `reference/corrections/R0531_last_sector.patch` (sha256 `aa855b409326292868143fb2a74fe7fd5fb89d7991c93bc269fa921cde9ab06c`), a `git diff` against the named commit `8aa205e5` (`a/src/machine/am_drive.c`, one hunk), `git apply --check` then `git apply` strictly after `R0530_level_latch.patch`; `reference/src/machine/am_drive.c` made equal to the result (`diff -r` clean); `MANIFEST.sha256` regenerated and compared with the old one (exactly two lines differ: the new patch's and `am_drive.c`'s); one row added to `reference/README.md`'s list (tag `frozen-reference-r0531`); `golden/` untouched. `tests/check_reference_frozen.sh` passes with two patches (30 listed files).

**One change to a frozen script, not in the spec, and why.** `tests/check_reference_frozen.sh` check (b) compared the README's list (sorted by the whole line, hash first) with the directory's (listed in file-name order). With one patch the two orders coincide; with two they differ in general, and the guard failed on the untampered tree. This is the latent defect R-0023-REFID anticipated ("a second patch added, the script's loop covering it"). The fix is one `| LC_ALL=C sort` on the directory list; the rest of the script is unchanged. It is the one edit outside the spec's list: Francesco may want to see it named in the freeze commit.

**Tests** (all in `tests/host/`; none appended to an older file):

| file | what |
|---|---|
| `test_pred.c` | T-PRED. `#include R0531_DRIVE_C` (the tree's `am_drive.c`), the 13 rows of the truth table (`--expect-old` asserts the old column), plus an exhaustive grid (PAL/NTSC, 6 first positions, 9 stream lengths incl. overruns, every start) against the A2.D1 model written independently. Fixed trees: 135 checks, 0 failures. CTL-UNFIXED: fails exactly P1, P3, P12 (+ the saturated-overrun grid cases); passes `--expect-old`. |
| `test_run.c` | T-RUN. The sectors' words are the drive's own synthesis of content A (read path), laid out as trackdisk does (832-word gap, 11 sectors at stride 544, 1 trailing word = 6,815 words); 11 rotations (each sector last once), one crossing word 0, the seam-straddle stream, the unsaturated 6,333-word stream. Both trees: 156 checks, 0 failures; CTL-UNFIXED: 24 failures (12 phases × 2: generation 10 of 11). |
| `build_variant.sh` | builds objects, T-PRED, T-RUN and the census (`docs/gate2_scratch/census.c`, used as the instrument, not copied) from any tree (repository, CTL `git archive e8325fe2`, a mutant). |
| `run_repro.sh`, `run_sweep.sh`, `run_makedir.sh`, `run_nowrite.sh`, `run_det.sh` | T-REPRO, T-SWEEP, T-MAKEDIR, T-NOWRITE, T-DET (ADF-gated: `SKIPPED (ADF absent)`, exit 0). Scratch copies in `mktemp -d`; the original's sha256 checked before and after. |
| `adf_tools.py`, `r0531_common.sh` | the OFS walker reused by path (`docs/gate0_scratch/ofs.py`), block diff, shared helpers. |
| `check_reference_correction_r0531.sh` | T-REFGUARD: passes on the tree (two patches) and on an untampered copy; fails on all ten tampers; strict application refused on an altered context, accepted on base + R0530 (17 lines). |
| `mutate_lost_sector.sh [--full]` | ML0–ML9 and CTL-UNFIXED, built from scratch copies, edits by pattern (exit 3 if absent). |

Root `CMakeLists.txt`: the registration lines only (`test_lost_pred`, `_ref`, `test_lost_run`, `_ref`; ctest `lost_pred*`, `lost_run*`; the verify lines for T-PRED, T-RUN, T-REFGUARD). The heavier instruments are Gate 3/4 runs outside ctest, as R0530's.

## 3. Results (logs in `logs/`, prefix `r0531_`)

- **T-REPRO** (`r0531_t_repro_after.log`, `…_before_ctl.log`): CTL-UNFIXED, both machines: phases 2016 and 2880 generation 7, blocks 880 885 1585 1586, 4 walker findings; phase 3456 generation 6, blocks 880 885 1586. Fixed, both machines: generation 8, blocks 880 885 1584 1585 1586, 0 findings, 25 directories at all three; the media of the two machines byte-identical in both forms.
- **T-SWEEP**: fixed — 22 phases × 2 machines, each 7 runs, generation 8, bad_sectors 0, 0 losses, 0 findings, 25 directories, media identical (68 PASS). CTL-UNFIXED — 154 runs, **18 losses, 14 of 22 sessions, four with two**, on each machine.
- **T-MAKEDIR**: fixed — 71 runs, 0 losses, generation 71, walker `dirs=53 errors=0 unref=0 bmx=0`, media identical. CTL-UNFIXED — 71 runs, **11 losses, generation 60**, 15 walker findings. Ran (not skipped). Original `Wb13_1.adf` unchanged (`921ccb7e…`) after every script.
- **T-NOWRITE**: the three titles, both machines: runs 0, generation 0, bad_sectors 0, diskette sha256 after = before (`r0531_t_nowrite.log`).
- **T-DET**: the corrected Reference run twice on the two-makedir disk at phase 2016: logs and media byte-identical (the new machine likewise).
- **T-GOLD / T-BAR** (`r0531_goldens.log`, R0530's `run_goldens.sh` unchanged; the pre-change tool built from `git archive e8325fe2`): PASS on every line for the three titles — F lines equal `golden/` byte for byte, Reference run twice identical, barrier streams identical (3,993,600 / 3,744,735 / 1,872,000), Oracle frames `VERDICT PASS`, `git diff --exit-code -- golden/` clean.
- **Mutants** (`r0531_mutants.log`, `--full`): ML0 passes everywhere; CTL-UNFIXED, ML1–ML9 killed as named (ML3 and ML4 are written `if (0 && (…))` because removing the condition leaves an unused variable under `-Werror`; ML9 is run on a scratch copy of `reference/`). The first run (`r0531_mutants_run1_ML3_build_error.log`) stopped at that ML3 build error, a harness fault, not a surviving mutant.
- **check_reference_frozen.sh**: PASS with two patches (`r0531_check_reference_frozen.log`). **`verify`** (`r0531_verify.log`, `build-r0531`): **31,211 `[PASS]`, 0 `[FAIL]`**, exit 0, including T-PRED, T-RUN, T-REFGUARD and R0530's own reference-correction check (unchanged, still passing with two patches). **ctest**: 221 tests; the first run (`r0531_ctest_run1_collided_with_verify.log`) was started beside a `verify` and the two collided on the shared storage-test scratch files (`verify` stopped with `am_storage_rpi4: the suite could not run`, `disk_io_diff` failed after 480 s; both runs kept as `…_run1_collided…`); `verify` re-run alone is the log above, and `disk_io_diff` re-run alone passed (4 min 15 s). All 221 pass; the four new ones (`lost_pred`, `lost_pred_ref`, `lost_run`, `lost_run_ref`) in under a second.
- **Board images** (`build-r0531-bench-rpi4`, `r0531-bench`, `AMINDS_BOARD_HASH=OFF`, `disk=wbtest.adf`; `build-r0531-rpi4`, `r0531-hash`, ON, `joy.adf`; options mirrored from the R0530 builds, plus `AMINDS_KICKSTART_ROM`): boot check **40/0** each (toolchain `RPI4_OBJDUMP`/`RPI4_READELF` from `/home/francesco/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin`). bench `kernel8.img` 891,396 B, sha256 `d337b6f219b159cadca73ab7673886426ea29be78809ec8beeecd3cb7ebdd2a6`; hash `kernel8.img` 912,720 B, `72822f50e0b456a2ac7b04a9c88f952ad8560bc942d909759e15a562a8d57beb`. **Built from the uncommitted tree, so the build identity is dirty: rebuild after the commit and check the identity clean (Gate 4).** The images carry the Kickstart bytes and are never committed.

## 4. The board sitting's disk (recipe, no ADF bytes in the tree)

The spec (§7) puts the scratch diskette on the card as the sheet's copy (`wbtest.adf`, the bench image's `disk=` name); it does **not** say to place it in `~/Amiga_Floppy`, so none is written there. Recipe (the original is read in place, never written):

```
python3 -B releases/R0531_Lost_Sector/docs/gate2_scratch/mk_board_disk.py ~/Amiga_Floppy/Wb13_1.adf <out>.adf <script>.txt
```

Rebuilt at Gate 3: script 578 bytes (limit 806), script sha256 `0c85ab96df74ade8853319a1d5116cbe982296a506cf473cfc97917912b3723f`, diskette sha256 `a450c5719831c5ecd2904c34dd664109a3ccfb054ac0eef7e5ec28ca19f7f556` — both **equal to `docs/gate2_scratch/board_disk.sha256`**; the original still `921ccb7e…`. Host run of that disk on the corrected new machine (`r0531_gate3_board_write.log`, `…_reboot.log`): 6,500 fields, 26 runs, `generation` 26, 0 losses, walker 0 findings, bitmap and tree in agreement; the reboot: 0 runs, generation 0, the diskette byte-identical.

**Discrepancy for the sitting sheet (spec §7).** The spec says the walker finds "35 directories (25 + T1 … T10)". The original `Wb13_1.adf` has **23** directories by the walker (the two-makedir disks give 25 = 23 + 2, as the spec's own T-REPRO figure), so the written board disk walks as **33 directories** on the host run, not 35. The sitting's check (b) should say 33 (23 + 10) unless the board's Workbench adds directories of its own (the host run adds none). This is a spec arithmetic slip, not a defect of the fix; T-MAKEDIR here uses 53 = 23 + 30 accordingly. Neither document was edited.

## 5. Not done / for the orchestrator

- No commit, no tag. `frozen-reference-r0531` is yours to create on the freeze commit.
- The board sitting itself is Francesco's.
- The Release Document's Gates table: row 3 left "running" (set in Job 1); Gate 4 owns "DONE".
