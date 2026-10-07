# R0531 specification — the corrected inside test for a saturated write run, in both trees, and its proof — Revision 1, 2026-10-07

**Model in force for this step: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Gate Model Policy default, rule 11); effort: the harness default (no `effortLevel` is set for this model in either settings file). Gate 1 draft, **before any blind Gate 2**. Governing text: `docs/adr_0061_a2.md` (**PROPOSED**, revision 1; this specification binds only if it is ratified, and §5 binds only if Francesco answers Q1 yes). Authority order while the release is open (Manifest §11.1): Manifest → the Release Document → this specification → acceptance tests → implementation. `file:line` citations are the tree at `e8325fe2`, read through `git show`; `docs/check_citations.py` checks every one, every figure below, and the truth table of §2 by recomputation.

## 1. Scope

One function, `span_inside_run`, in `src/machine/am_drive.c` and in `reference/src/machine/am_drive.c` (the second by base plus a recorded patch, §5). No header, no field, no `sizeof`, no other function, no timing. Gate 3 edits **nothing else** under `src/`, `include/`, `reference/` except the §5 bookkeeping; the root `CMakeLists.txt` gets the registration lines for the tests of §3 (precedent R0530) and nothing else.

## 2. The change

`span_inside_run` (`src/machine/am_drive.c:303-317`) tests two clauses. The first, `src/machine/am_drive.c:309`, becomes (the second clause, `:312-315`, is **unchanged**):

```c
    /* An unsaturated run is a stretch of the ring starting at wspan_first, and the span must lie in it.
     * A saturated run (wspan_len == len) covers every position, so the linear offset says nothing about
     * a span: its words are all in the ring and the seam clause alone decides (R0531, ADR-0061 A2). */
    if ((uint32_t)drive->wspan_len < len && (offset + count) > (uint32_t)drive->wspan_len) {
        return 0;
    }
```

The identical hunk applies to `reference/src/machine/am_drive.c` (identical to the named commit's file: R0530's patch touches the chipset only). The two **candidate** patches are `docs/gate1_evidence/candidate_src.patch` (against `src/machine/am_drive.c` at `e8325fe2`) and `docs/gate1_evidence/candidate_reference.patch` (against the **named commit** `8aa205e5` plus `reference/corrections/R0530_level_latch.patch`); `docs/check_citations.py` re-applies both strictly in a scratch extract and compares the results with the tree's file. Gate 3 regenerates the Reference patch under its final name (§5) and records its sha256; the candidate's is not the final one's.

Formal statement (ADR A2.D1), with `len = trk_len`, `offset = (start + len − wspan_first) mod len`: the span is inside iff **(C1)** `wspan_len = len` or `offset + count ≤ wspan_len`, **and (C2)** `((wspan_last + len − start) mod len) + 1 ≥ count`.

### Truth table (the predicate; `count` = 542, `SECTOR_DECODE_WORDS`)

`old` is the unfixed arithmetic, `new` the corrected one; `check_citations.py` recomputes both columns from the formula above (a model, not the C text) and asserts them.

| id | what | len | first | wlen | last | start | old | new |
|---|---|---|---|---|---|---|---|---|
| P1 | last sector of a 6,815-word stream (the defect) | 6334 | 0 | 6334 | 480 | 6272 | 0 | 1 |
| P2 | the sector before the last | 6334 | 0 | 6334 | 480 | 5728 | 1 | 1 |
| P3 | the last sector, crossing word 0 | 6334 | 5862 | 6334 | 8 | 5800 | 0 | 1 |
| P4 | the first sector, after the leading gap | 6334 | 0 | 6334 | 480 | 832 | 1 | 1 |
| P5 | a sector straddling the seam | 6334 | 0 | 6334 | 480 | 400 | 0 | 0 |
| P6 | unsaturated 3,000-word run from 100; a remnant straddling the run's start | 6334 | 100 | 3000 | 3099 | 90 | 0 | 0 |
| P7 | unsaturated 6,333-word run; a span starting at the one unwritten position | 6334 | 0 | 6333 | 6332 | 6333 | 0 | 0 |
| P8 | the same run; a sector ending at the run's last word | 6334 | 0 | 6333 | 6332 | 5791 | 1 | 1 |
| P9 | exactly one revolution; a sector ending at the last word | 6334 | 0 | 6334 | 6333 | 5792 | 1 | 1 |
| P10 | exactly one revolution; a sector crossing word 0 (the seam edge inside) | 6334 | 0 | 6334 | 6333 | 5800 | 0 | 0 |
| P11 | 6,815-word stream; a sector starting just after `wspan_last` | 6334 | 0 | 6334 | 480 | 481 | 1 | 1 |
| P12 | NTSC (6,392): the last sector of a 6,815-word stream | 6392 | 0 | 6392 | 422 | 6272 | 0 | 1 |
| P13 | NTSC unsaturated 6,391-word run; a span at the one unwritten position | 6392 | 0 | 6391 | 6390 | 6391 | 0 | 0 |

## 3. Tests — all in `releases/R0531_Lost_Sector/tests/host/`, none appended to an older release's file

Every dual-tree test is built twice from one source, as R0530's: against the new machine's objects and against the Reference's (`-DR0531_TREE_REFERENCE`, the Reference's include path). Each states its failing "before" form, run against a **control tree** built from `git archive e8325fe2` (CTL-UNFIXED), and its passing "after" form.

- **T-PRED — the predicate, both saturated and unsaturated, unit level.** The test `#include`s the tree's `am_drive.c` (the pattern of `tests/machine/test_cpu_dispatch_index.c` and `tests/bench/bench_dispatch_cost.c`, which include a machine source file to reach a static function) and calls `span_inside_run` on a hand-built `am_drive_t` (`trk_len`, `wspan_first`, `wspan_len`, `wspan_last`) for every row of the truth table: the `new` column must hold in the corrected trees; against CTL-UNFIXED the `old` column holds and **P1, P3, P12 fail**. Hand-injected run fields are existing practice (`tests/machine/test_disk_drive.c:195` and `:488` set `wspan_len = m->drive.trk_len`). Both trees; PAL and NTSC.
- **T-RUN — the real layout through the machine.** A saturated 6,815-word write assembled in guest memory (leading gap of 830 words, eleven sectors in trackdisk's order, the tail overrunning the gap) and armed through the DMA path as `tests/machine/test_disk_drive.c` does (`arm_dma`, `seed_rotation`), once per physical sector as the last in the stream (eleven phases), plus one phase where the last sector crosses word 0: **all eleven sectors applied, `generation` advancing eleven times** (the medium prepared so every sector differs), `bad_sectors` 0, the medium equal to the sectors sent. The existing seam test (`tests/machine/test_disk_drive.c:1200-1230`, 6,934 words of `$AAAA`) is **kept unchanged and still passes** (no sector in it). A stream with a sector straddling the seam: that sector neither applied nor counted (P5 at machine level). A stream of 6,333 words with eleven sectors: all applied, unsaturated (P8's analogue). Failing before: against CTL-UNFIXED the last sector of every 6,815-word phase is refused (`generation` advances ten times).
- **T-REPRO — the deterministic reproduction of the board's state, both machines.** The scratch copy of `Wb13_1.adf` whose `s/startup-sequence` is `docs/gate0_scratch/ss_min2.txt` (built by `mkss.py`; the original read in place and its sha256 re-checked at the end), the drive's `word` set before the boot to **2016** and **2880** (a scratch-only phase shift, the Gate 0 harness's `word0`), 3,000 fields. **Before** (CTL-UNFIXED, both trees): `generation` 7, blocks changed against the original exactly 880, 885, 1585, 1586; the OFS walker reports 4 findings, all on block 1584 (the card's state). **After** (both trees): `generation` 8, blocks changed exactly 880, 885, 1584, 1585, 1586, **0 walker findings**, 25 directories. A third phase, **3456**, is the two-loss case: before `generation` 6, blocks 880, 885, 1586 (the walker finds 1584 and 1585 stale); after as above. The two machines' media byte-identical in both forms. Expected values are recorded in `docs/gate1_evidence/repro_phases.txt`, which `check_citations.py` parses against the specification.
- **T-SWEEP — the 22-phase sweep.** The same disk at phases 0, 288, …, 6048 (22), both machines: after the fix **7 runs, `generation` 8, `bad_sectors` 0, 0 walker findings, 25 directories, the two media byte-identical, at every phase** (`docs/gate1_evidence/sweep_fixed.txt`); the loss census (a valid sector of a run, written by the run, refused by the model, medium differing) is 0. Before the fix (CTL-UNFIXED; Gate 0's logs): 154 runs, 18 losses, 14 of 22 sessions losing at least one sector. The census reads a replica of the **corrected** predicate in the harness, never of the old one.
- **T-MAKEDIR — the guest scenario.** A scratch copy of `Wb13_1.adf` with an edited startup-sequence (`docs/gate0_scratch/mkss.py`) — two makedirs (`ss_min2.txt`) and thirty (`ss_min30.txt`, 6,500 fields) — **gated on the presence of `~/Amiga_Floppy/Wb13_1.adf` and the Kickstart ROM** (absent: the script prints `T-MAKEDIR: SKIPPED (ADF absent)` and exits 0, and Gate 4's log must show it **ran**); it never writes the original (its sha256 is read before and after and must be `921ccb7e…`) and works on `mktemp -d` copies deleted on exit. After the fix, both machines: thirty makedirs end with **0 losses, `generation` 71, 30 new directories, the bitmap and the tree in agreement, the two media identical** (`logs/r0531_fix_new_min30_6500.log`, `logs/r0531_fix_ref_min30_6500.log`). Before: 11 losses over 71 runs (the root four times), `generation` 60, hash slots outside the disk. The OFS walk is `docs/gate0_scratch/ofs.py` (R0530's, guarded against out-of-range block numbers), reused by path.
- **T-NOWRITE — the goldens write no disk.** The Gate 0 harness (a watcher on `recording`, the medium's `generation` and its hash) over *State of the Art* (12,800 fields), *Capricorn One* (12,000), *Workbench 1.3* (6,000), on the **corrected** Reference and the corrected new machine: `runs=0`, `generation` 0, `bad_sectors` 0, and the diskette's sha256 after equals before. Measured at Gate 1 on the committed Reference: `docs/gate1_evidence/nowrite_{soa,cap,wb}.log`.
- **T-DUAL — no existing dual-tree test changes.** `verify` passes in full; any test that runs both trees on a writing guest is listed by Gate 3 (R-0061-DUAL) and shown unchanged or its assertion amended where a ratified rule changed, never silently.
- **T-GOLD / T-BAR — the goldens and the barrier streams** (Gate 4; the instrument is R0530's `releases/R0530_Workbench_Hang/tests/host/run_goldens.sh`, called unchanged: its arguments `<tools-dir> <pre-tools-dir> <work-dir>`). The corrected Reference's F lines equal `golden/<title>/manifest.txt`'s byte for byte for the three titles; the Reference run twice gives identical rows; the corrected new machine's `--barriers` stream is byte-identical to the unchanged machine's (3,993,600 / 3,744,735 / 1,872,000 barriers); the Oracle's `frames` comparison `VERDICT PASS`; `git diff --exit-code -- golden/` clean. **Measured at Gate 1 on a scratch build of the candidate patch (both trees), PASS on every line: `docs/gate1_evidence/goldens_corrected.log`.** A T-BAR difference stops Gate 4 for Francesco.

## 4. Mutants and controls (`tests/host/mutate_lost_sector.sh`, scratch copies of the tree, never the repository)

Each variant is built from a scratch copy of `src/`, `include/`, `reference/`; every named killer must fail on it, and `ML0` must pass everywhere. A mutant that survives and is not named equivalent fails the script. The edits are made by pattern and **exit 3 if the pattern is absent** (a vacuous mutant is an error).

| id | variant | must be killed by |
|---|---|---|
| ML0 | the unedited corrected copy (the control) | nothing fails |
| CTL-UNFIXED | `e8325fe2`'s sources | T-PRED (P1, P3, P12), T-RUN, T-REPRO, T-SWEEP, T-MAKEDIR, both trees |
| ML1 | the saturation test `wspan_len < len` → `wspan_len <= len` (the unfixed behaviour, since `wspan_len ≤ len`) | T-PRED P1, P3, P12 |
| ML2 | `wspan_len < len` → `wspan_len + 1u < len` | T-PRED P7, P13 |
| ML3 | the first clause removed altogether | T-PRED P6, P7, P13 |
| ML4 | the seam clause removed | T-PRED P5, P10; T-RUN's seam stream |
| ML5 | `len` replaced by the PAL constant 6334 in the saturation test | T-PRED P13 (NTSC) |
| ML6 | fixed in `src/` only (the Reference unedited) | T-PRED, T-RUN, T-REPRO in the Reference form; the media-equality line of T-REPRO |
| ML7 | fixed in `reference/` only | the same in the new-machine form |
| ML8 | the second clause's `+ 1u` dropped (off by one) | T-PRED P9 and the sector ending at `wspan_last` in T-RUN |
| ML9 | the reference patch altered in one byte (context) or the README row's sha256 | T-REFGUARD (§5) |

## 5. The Reference's correction — conditional on Francesco's answer to Q1 (ADR A2.D3)

If yes, by the procedure of `reference/README.md` and ADR-0023 A1.D5, unchanged: (1) **one new patch file** `reference/corrections/R0531_last_sector.patch`, a unified diff against the named commit (paths `a/src/machine/am_drive.c`), never editing an existing patch ("never edit an existing patch, and never touch a path outside those two trees." — `reference/README.md:42-43`); (2) applied strictly, `git apply --check` then `git apply`, after `R0530_level_latch.patch` (file-name order); (3) `reference/src/machine/am_drive.c` made equal to the result; (4) `reference/MANIFEST.sha256` regenerated; (5) a row added to the README's correction list, with sha256, release and tag `frozen-reference-r0531` (the list must equal the directory exactly, `tests/check_reference_frozen.sh`'s check (b)); (6) "regenerate-and-compare" of the goldens: re-export the three titles with the corrected Reference into a scratch directory and compare the F lines with `golden/` — **the committed files change only where the comparison shows a difference; Gate 1 measured none** (T-GOLD).

- **T-REFGUARD** (`tests/host/check_reference_correction_r0531.sh`, the R0530 harness extended to two patches, in this release's own file): the guard passes on the tree as it is (two patches) and on an untampered scratch copy; it **fails** on a scratch copy with: one byte changed in `reference/src/machine/am_drive.c`; the second patch deleted; the second patch edited; an extra file under `reference/src`; the README row's hash changed; the row removed; a stale row added; a third patch added without a README row (manifest regenerated); the second patch, the manifest and `reference/` changed together and consistently with the README untouched; and strict application: the second patch **refused** against a base with one context line altered, and accepted against the unaltered base plus `R0530_level_latch.patch`. Nothing in the repository is modified.
- The tag is created by Francesco's release flow at Gate 5, as `frozen-reference-r0530` was; `frozen-reference` (`8aa205e5`) and `frozen-reference-r0530` stay.
- If Q1 is **no**: §5 and ML6/ML7's Reference halves, T-REFGUARD and the T-PRED/T-RUN/T-REPRO Reference forms are dropped, the Reference forms of T-PRED and T-REPRO are **kept as the documented-difference check** (they must fail on the unfixed Reference, in the expected way, and the second patch is not written), and R-0061-DUAL becomes load-bearing.

## 6. Gate 4 acceptance (host)

1. The new tests of §3 pass; the mutants of §4 are killed as named; `ML0` passes.
2. `verify` (the full pipeline): every `[PASS]`, 0 `[FAIL]`; the existing suites unchanged (`tests/machine/test_disk_drive.c` untouched, including its seam test).
3. R0517's `acceptance.sh`: the Oracle's frames and progress comparisons PASS at **ε = 0** on the three titles; barriers identical; `tests/check_reference_frozen.sh` PASS with the second patch.
4. T-GOLD / T-BAR of §3 on the committed tree.
5. The board images built and boot-checked at **40/0** each (the hash image and the bench image, as at R0530); the image identity clean.

## 7. Board sitting (Francesco; batched with R0532's)

A scratch copy of `Wb13_1.adf` with a startup-sequence of **ten makedirs** (built on the host by `mkss.py`; its sha256 recorded) is put on the card as the sheet's copy; the board boots it with the bench image, writes, and is **power-cycled**; then the card's file is taken to the host and: (a) its sha256 is recorded; (b) the OFS walker over it finds 0 findings, 10 new directories, bitmap and tree in agreement; (c) the board's counters at the end satisfy `gen` = `wt_sectors` and `wt_failures` = 0 (the sitting of 2026-10-07's `logs/r0528_P1.log:100-102` shows the form); (d) the host run of the *same* scratch disk and fields gives a `generation` equal to the board's, and — as a strongest check, not a pass condition by itself — a dump whose sha256 equals the card file's; a difference there with (b) and (c) holding is reported to Francesco as a finding (R0522 established board = host over a boot, not over a write session); (e) the card's disk is then **booted again** and Workbench reaches its desktop (R-WB1 on the board). The sitting also serves R-0061-BOARD. Nothing here is performed by Claude: the sitting is Francesco's alone.

## 8. What this specification does not do

No counter of refused sectors (Q3), no tool in `tools/` (Q4), no change to D5.1/D5.2, no re-reading of R-WB1 (R-0061-HIST), no edit of `golden/`, and no ADF byte or ROM byte in any document (hashes, block numbers and structure fields only).

## 9. Register (this specification's rows; the ADR's Register is `docs/adr_0061_a2.md`)

| row | owner | trigger |
|---|---|---|
| R-0061-LAST | R0531 | closes at Gate 5 with the fix, tests and (if Q1 yes) the second patch frozen |
| R-0061-DUAL | R0531 Gate 3 | the enumeration of dual-tree tests on a writing guest; `verify` after the fix |
| T-MAKEDIR skipped | R0531 Gate 4 | the Gate 4 log showing `SKIPPED` for T-MAKEDIR (fails the Gate) |
| T-BAR difference | Francesco | any byte difference in a barrier stream stops Gate 4 for him |
| R-0061-BOARD | R0531 Gate 4 | the batched board sitting of §7 |
