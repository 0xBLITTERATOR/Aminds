# R0556, Gate 5: the freeze, 2026-11-09

The session ran this freeze (Opus 5.5, `claude-opus-5-5`). By default Gate 5 runs on Sonnet; running it on Opus is a recorded deviation under rule 14, and his R5 a put Gates 4 and 5 on the session in use.

## 1. What the freeze rests on

- **Gate 3** (`gate3_implementation_notes.md`):
  - `verify` exit 0 on a clean clone of `5f3ff291`;
  - `test_spooky_pictures` 42 checks, 0 failures, in both trees (17 of 42 failed on the unchanged trees);
  - all 11 mutants killed in both trees;
  - the patched Reference's F and END lines equal `golden/` on the three titles;
  - the Oracle, machine against the patched Reference, PASS at epsilon = 0 on the three titles and on *Spooky Town* (18,500 fields).
- **Gate 4, host part** (`gate4_host_evidence.md`):
  - R0541's cores Oracle: every check holds on the three titles (exit 5 for the `rcm` host-measure finding only, as at R0553);
  - R0553's Spooky Town Oracle: PASS, serial and cores, epsilon = 0.
- **Gate 4, board: row 1 only** (`tests/target/sitting_2026-11-09/`). `kernel8-r0556-f-spooky.img`, capture `r0556_f_spooky.log`: no `FATAL`, `WARNING`, `throttled`, `refused` or `torn`.

  His answers, verbatim (`statement_words_verbatim.txt`):
  - *"1. SI"*: the three HAM scenes and the four line-drawn scenes are there and as in his pictures;
  - *"2. rallentato e subito dopo veloce con crepitii"*: the sound in those scenes.
- **Rows 2-6 not run, by his decision.** Asked *"dobbiamo fare per forza le righe 2-6?"*, he was offered three options:
  - (a) row 5 only;
  - (b) none: "Chiudo R0556 sulle prove del PC e registro che il controllo sulla scheda passa alla seduta di R0555";
  - (c) all of them.

  His words: *"b niente"*. R6 a's six-row sitting is therefore amended by him to row 1. The board checks of the three acceptance titles and the board Oracle pass to R0555's Gate 4 sitting (its Q6 a already names them), on a tree that carries R0556 (row R0556-BOARD below).

## 2. The declared differences

1. **Spooky Town's speed in the HAM scenes (R0556-HAMSPEED, owner R0555).** Against R0553's sitting:

   | t (s) | R0553 `ratio` | R0556 `ratio` |
   |---|---|---|
   | 100-110 | 100 | 92-95 |
   | 155-165 | 100 | 92-94 |

   - The catch-up follows at 111-122. His ear: *"rallentato e subito dopo veloce con crepitii"*.
   - The cause: Agnus now fetches four planes and Denise decodes six, where the machine fetched and showed nothing before.
   - The other slow stretches are R0553's, at most one point lower (R-SPEED-SPOOKY).
   - **R0555 does not close until *Spooky Town* keeps real time in these scenes too.** This is written into R-SPEED-SPOOKY's closing rule.
2. **Spooky Town's audio changes in 114 fields of the cathedral scene (t ≈ 127.9-134.3).**
   - The blitter's timing is unchanged by construction.
   - Hypothesis, not verified: before A4 the line wrote its pixels from BLTDPT stepped by C's modulo, into memory that may hold the samples.
   - The change is exact against the patched Reference.

## 3. `verify` on a clean clone of the freeze head

- **The clone.** `abe71fe8` (the branch head before this record), at `/home/francesco/aminds-build/r0556-g5verify/vclone`, `git clone --no-hardlinks`, detached, status clean. Built with `cmake -B build-verify -S . -DCMAKE_BUILD_TYPE=Release` and `cmake --build build-verify -j3 --target verify`, `TMPDIR` outside the clone.
- **The result.** `VERIFY_EXIT=0` (21:54-22:52):
  - 48,153 lines, 33,108 `[PASS]`;
  - the 54 `[FAIL]` strings are the mutant runners' and guards' quoted expected failures, the same count as at Gate 3;
  - the log's sha256 begins `b044702f1f82a93c` (not committed).
- **The tree.** `abe71fe8` differs from Gate 3's verified `5f3ff291` only in documents, the image script, the run sheet and the sitting record, none of them a build input of `verify`.

## 4. Tag, merge and delivery

- **The tag.** `frozen-reference-r0556` is an annotated tag on `12d14c8b`, the Gate 3 commit where the Reference's correction reached its final form, following R0549's and R0551's precedent. `git diff 12d14c8b f8461de6 -- reference` is empty. The patch is `reference/corrections/R0556_spooky_pictures.patch`, sha256 `7f06f2bcbb67183424bf877afab53fd5aa4b6b2fc264541ff6344e9ba1cbdfa9`.
- **The merge.** `r0556-gate0` at `f8461de6` was merged into `main` as `dabf1c90` (`--no-ff`), with no conflict. Against the branch, the merged tree adds only `main`'s documents: Manifest v2.2 and its covering note, `CLAUDE.md`, the ledger and the C-BL21 row fix. None of them is a build input, so section 3's verification stands for `main`.
- **The shipped image.**
  - **Build.** From a clean clone of `dabf1c90` in `/home/francesco/aminds-build/r0556-freeze/`, configured with the ROM and `-DAMINDS_IMAGE_NAME=r0556-shipped` only, so it takes the default diskette `Wb13_1.adf`.
  - **Configure output:** `R0546 flip: ON, cut: ON, cal: OFF` and `R0542 cores: ON, K: OFF, FORCE_WAIT: OFF`.
  - **Boot-image check:** `check_rpi4_boot_image.sh` gives 41 PASS and 0 FAIL.
  - **It is the sitting's F *Workbench 1.3* image** (`kernel8-r0556-f-wb13.img`, `r0556-bench-f`) except for its 13-character name: 7 bytes differ, and with the name substituted back the files are byte-identical.
  - **Placed as** `/home/francesco/aminds-target-images/kernel8-r0556-shipped.img`: **937,692 bytes, sha256 `5cab25cb5fd315fc06da5686076cec0629e74f8b87863528187365aa00d22bb0`**, with a fresh `SHA256SUMS`.
  - **Removed from that directory:** the sitting's six kernels and R0553's shipped image, all rebuildable. `config.txt` and `fw-2026-10-06/` were kept.

## 5. The register at the freeze

- **Re-decided (`HISTORICAL_BOOT_MILESTONE_STATE.md`), each annotated:**
  - **C-BL21**, by ADR-0036 A4;
  - **CC-14**, by ADR-0026 A2;
  - **C-DN3**'s BPU = 7 clause, by ADR-0037 A2;
  - **C-CX6**, annotated.
- **Closed:** **R-BPU7** (the Reference's residual register, `PLATFORM_INPUT_MILESTONE_STATE.md`), on his *"1. SI"*.
- **Updated (`SIMD_PATHS_MILESTONE_STATE.md`):**
  - **R-SPEED-SPOOKY**: the HAM scenes' slow-down is added, with his goal, verbatim: *"ok l'obiettivo è spooky a ratio=100 su ogni frame"*;
  - **R-SPOOKY-CREDITS**: the photographs read, unchanged by R0556, and R0557 proposed.
- **New (`SIMD_PATHS_MILESTONE_STATE.md`):**
  - **R-SPOOKY-COLUMNS** (R0557 if opened);
  - **R-SPOOKY-VLINES** (presentation; no test, by his words);
  - **R0556-BOARD** (R0555's sitting);
  - **R-SPOOKY-CATH-AUDIO** (research).

## 6. Deviations

1. **The model.** Gates 3-5 ran on Opus 5.5 (rule 14; his R5 a).
2. **The sitting was cut to row 1** by his decision (section 1), not by a stop.
3. **The run sheet's times were the host's**, as the run sheet said. The scenes fell where predicted (`BPLCON0=$7A00` at t = 100-110, 155-165, 200-210).
4. **A two-boot test of the vertical lines was proposed and withdrawn** at his word: *"Non farmi fare prove inultili le linee verticali nelle scene iniziali con gli alberi ci sono sempre state"*. The session had not first checked whether the lines were known; it recorded his words and the row R-SPOOKY-VLINES instead.
