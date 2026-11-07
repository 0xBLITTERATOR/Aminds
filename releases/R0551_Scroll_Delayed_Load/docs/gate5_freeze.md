# R0550 and R0551, Gate 5: the joint freeze, 2026-11-07

The session ran this freeze (Opus 5.5, `claude-opus-5-5`). By default Gate 5 runs on Sonnet; running it on Opus is a recorded deviation under rule 14, because Opus is the model in force for this session. The two releases are frozen together because they were integrated on one branch (`r0550-r0551-int`) and read at one board visit. This record serves both; R0550's Release Document points here.

## 1. What the freeze rests on

- **R0551, Gate 4 host part** (`gate4_host.md`): `verify` exit 0 on a clean clone; the cores Oracle at epsilon = 0 on the three titles, against the corrected Reference.
- **R0550, Gate 4 host part** (`releases/R0550_Presented_Area/docs/gate4_host.md`): `verify` whole; the Oracle at epsilon = 0; the images rebuilt byte-identical.
- **The integration** (`integration_notes.md`): merged with no conflict and no re-cut; `verify` exit 0; the cores Oracle at epsilon = 0.
- **The board visit, set 1, read PASS (row 7)** (`gate4_board_visit.md`):
  - board Oracle PASS on *Capricorn One*, 11,028 fields, covering the 804 corrected fields;
  - board Oracle PASS on *Workbench 1.3*, 11,185 fields;
  - his words: "r2: non lineetta".
- **The board visit, set 2, read PASS (row 8)** (`releases/R0550_Presented_Area/docs/gate4_board_visit.md`):
  - 672 x 512 presented, with five buffers;
  - the "p" whole;
  - Workbench's border bands, equal and blue;
  - R-KBD-SOTA: no loss seen.
- **The reading rule was amended twice during the visit, each amendment recorded in R0550's specification:**
  - **K1** (8.K1), the session's correction of its own rule, written before the captures it governs;
  - **B1** (8.B1), Francesco's decision R0550 Q-BORDO, taken after the captures and recorded as such.

## 2. `verify` on a clean clone of the integration head

- **The clone.** A clean clone of `55e43ec8` at `/home/francesco/aminds-build/r0550-r0551-g5verify/vclone`, made with `git clone --no-hardlinks`, detached, status clean. Built with `cmake -B build-verify -S . -DCMAKE_BUILD_TYPE=Release`, then `cmake --build build-verify -j3 --target verify`, with `TMPDIR` in the scratch directory.
- **First attempt: stopped by a full disk.** `/` had 732 KB free, so the build failed at 35 % (`amcheck binary not found after build`). The session deleted the build trees of earlier Gates and research records, whose results are recorded in committed documents. That freed about 35 GB. The verify build directory was then rebuilt from nothing.
- **Second run: green.**
  - Exit 0, ending with `=== RESULT: ALL CHECKS PASSED ===`.
  - 47,995 lines, 32,983 `[PASS]`.
  - The 54 `[FAIL]` strings are the mutant runners' and self-tests' quoted expected failures, the same count as at R0550's Gate 4 and R0549's freeze.
  - T-WAKE-LAT read `real: p90 334 ns below 550 ns` on an idle host.
- **The commit verified.** `55e43ec8` is the integration head with the two amended readers (K1, B1) and the Gate 4 board records. The readers' self-tests (85 cases) and mutants (43 killed) were run separately; they are not wired into `verify`, as at Gate 4.

## 3. Tag, merge and delivery

- **The tag.** `frozen-reference-r0551` is an annotated tag on `a55163eb`. That is R0551's last Gate 3 commit, where the Reference's correction reached its final form, following the precedent of `frozen-reference-r0549` and `-r0531`. `git diff a55163eb 55e43ec8 -- reference` is empty. The patch is `reference/corrections/R0551_scroll_delayed_load.patch`, sha256 `f827ead56927485bcefeefd70441ca4132d8ad75035d78c4420c1c4e5d08debb`, listed in `reference/README.md`.
- **The merge.** `r0550-r0551-int` was merged into `main` (`3a4ab5b2`, `--no-ff`) with no conflict. The merged tree differs from the verified `55e43ec8` only in `COMPONENTS_ON_CORES_MILESTONE_STATE.md` and `NEXT_BENCH_SITTING.md`. Both are documents and neither is a build input, so the verification stands for `main`.
- **The shipped image.**
  - **Build.** From a clean clone of `3a4ab5b2` in `/home/francesco/aminds-build/r0551-freeze/`, configured with only the ROM and `-DAMINDS_IMAGE_NAME=r0551-shipped`, so it takes the default diskette `Wb13_1.adf`.
  - **Configure output:** `R0546 flip: ON, cut: ON, cal: OFF` and `R0542 cores: ON`.
  - **Boot-image check:** `check_rpi4_boot_image.sh` gives 41 PASS.
  - **It is the visit's P3 image (`kernel8-int-p3-wb13.img`, `r0551-bench-i`, *Workbench 1.3*) except for its 13-character name:** 7 bytes differ, and with the name substituted back the files are byte-identical.
  - **Placed as** `/home/francesco/aminds-target-images/kernel8-r0551-shipped.img`: **937,692 bytes, sha256 `45d86e42496df645517dcc0d577d8b1028322afa2a1bdd7005d6e0de34116543`**, with a fresh `SHA256SUMS`.
  - **Removed from that directory:** the visit's ten kernels, R0549's shipped image and the old `SHA256SUMS`, all rebuildable. `fw-2026-10-06/` was kept.

## 4. The register at the freeze (`COMPONENTS_ON_CORES_MILESTONE_STATE.md`)

- **Closed:**
  - **R-CAPRI-LINE**, by R0551.
  - **R-CAPRI-LEFTCOL's horizontal half**, by R0550. The vertical half is now R-PA-VERT.
- **Read:**
  - **R-KBD-SOTA**: no loss seen in one boot each with the mouse moved. It is not proved absent, and the FIFO depth is still unsourced. The row is left for the closure audit to place.
  - **R-PA-FW**: the request was granted on every P boot.
- **New from R0551:**
  - R-DNHIST-REF;
  - R-BPL0DAT-2ND;
  - **R-REF-IMG-SIZE**: a Reference board image no longer builds. The fix is a HAL edit and is Francesco's call; it was not made here;
  - the conventions C-DN11 and C-DN12, in A1.6's text, verbatim.
- **New from R0550:**
  - the convention C-PA1;
  - R-PA-VERT and R-PA-TUBE;
  - R-PA-720P, not read: no photograph was taken;
  - R-PA-REGRANT, dormant.
- **Ended: the promise "`-DAMINDS_FLIP_CORE=OFF` reproduces R0543's image byte for byte"** (R0550 D2 a). `CLAUDE.md` item 1 is updated to say so.
- **Unchanged:** R-WRITETEST-R0549. The floppy write test of the shipped image is still owed if he wants it. Neither release touches the disk path.

## 5. Deviations

1. **The model.** Gates 4 and 5 ran on Opus 5.5 rather than Sonnet (rule 14, the session in force). Gates 2 and 3 of R0551 ran on Opus by his Q5 a.
2. **Errors at the visit, each found and recorded (R0550's `gate4_board_visit.md`):**
   - P1 was not checked against its stop;
   - the original keyboard rule could not be met with a mouse alone;
   - P5's control image was wrong in the run sheet;
   - the border question was one State of the Art could not answer.
3. **One board Oracle attempt** left `REFEXPORT_NEW` unset and was refused before it compared anything.
4. **`verify`'s first attempt** ran out of disk.
