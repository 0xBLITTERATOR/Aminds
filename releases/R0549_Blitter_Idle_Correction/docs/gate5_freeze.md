# R0549 Gate 5 — the freeze, 2026-11-01

Run by the session (Opus 5.5, `claude-opus-5-5`; Gate 5 runs on Sonnet by default, on Opus here: a recorded deviation under rule 14, the session in force).

## 1. What the freeze rests on

- **Gate 4, host part** (`gate4_host.md`): `verify` green on a clean clone, and the Oracle at ε = 0 on the three titles against the corrected Reference.
- **Gate 4, board part** (`gate4_board_sitting.md`):
  - Francesco's sitting of 2026-11-01 read clean, and the board Oracle is PASS on *Capricorn One* (12,164 fields) and *Workbench 1.3* (3,407).
  - His statement is complete: "fantasmi: no"; "la musica finisce insieme alla ballerina- >SI"; "free memory 887200"; "scatti o lampi no, immagine in ritardo no, firmware del 6 ottobre sì."
  - **The write test was not done**, by his decision ("test scrittura no"). The plan had asked for it, but the session built no kernel for it.

## 2. A3.6's disclosed comments

A3.6 left this to Gate 5: correct the comments with a byte-identity proof of the sat images, or keep them disclosed.

- **Corrected in the machine tree** (commit `1033dce3`). Only the comment text changed; the line count is unchanged.
  - `include/aminds/am_chipset.h`: `blt_claimed` is now set "where the claim is decided (A3: a word moves)". It used to say "where the blitter takes the slot".
  - `src/machine/am_chipset.c`: at the claim site, D5-A3.3 now reads "(D5-A3.3, C-BL25: at BLTPRI = 1 its duration does not depend on the 68000)".
- **Byte-identity proof.**
  - `build_r0549_images.sh 1033dce3 /home/francesco/aminds-build/r0549-g5` gave ALL CHECKS PASS.
  - **The three F images are identical to the sat ones**: the same sizes and sha256 for `kernel8.img` and the ELF.
  - The two H images differ from the sat ones in 36 bytes. Those bytes are the commit identity in the banner (`board-hash=on id=`). With the identity substituted back, both are byte-identical.
- **Kept disclosed in the Reference.** The Reference's header (`reference/include/aminds/am_chipset.h:1254-1266`) and its claim-site comment keep the old wording. Correcting them would change the Reference correction's patch after the sitting. They are carried for the next Reference correction (section 5).
- **The pin moves.** B12's two R0549 pins (`tests/check_smp_barrier.sh`) pin the source text, so the comment correction moved them. Each previous value is recorded on its line:
  - `src/machine/am_chipset.c`: `18cbd3d4…` → `481004e0…`;
  - `include/aminds/am_chipset.h`: `3b152acc…` → `2ba456fa…`.

  CS7, the preprocessed identity, did not move: comments with an unchanged line count leave the preprocessed text unchanged.

## 3. `verify` on a clean clone

- **Clean clone of `7e7d0f88`** (`/home/francesco/aminds-build/r0549-g5verify/vclone`): `git clone --no-hardlinks`, detached, status clean; `cmake -B build-verify -S . -DCMAKE_BUILD_TYPE=Release && cmake --build build-verify -j3 --target verify`, `TMPDIR` in the scratch directory.
- **First run: stopped at B12.** B12 pins the R0549 source text, and the comment correction had changed it. The pins were re-cut (section 2).
- **Second run: stopped at T-WAKE-LAT** (`real: p90 584 ns`; the threshold is 550). That run had a research agent running on the same host. Run alone, still under that load, the test read 666, 792 and 667 ns. On the idle host it passed twice.
- **Third run, on the idle host with nothing else running: green.** Exit 0, with the final `=== RESULT: ALL CHECKS PASSED ===` in one run. It printed 46,664 lines and 32,574 `[PASS]` lines. T-WAKE-LAT read `real: p90 334 ns below 550 ns`, the same as at R0546's freeze. The 54 lines that print `[FAIL]` are the mutant runners' quoted expected failures: each sits on a `[KILLED]` or `[info]` line, and no other `[FAIL]` line was printed.
- **The timing test is a host measure of pthread wake-up.** Under load it reads high, which is the known behaviour recorded at R0546's freeze and in `correction_plan.md` step 8. R0549 changes nothing it measures.

## 4. Tag, merge and delivery

- **The tag.** `frozen-reference-r0549` is an annotated tag on `a4784cb5`. That is the Gate 3 commit where the Reference's correction reached its final form, following the precedent of `frozen-reference-r0531` on R0531's Gate 3 commit. `git diff a4784cb5 7e7d0f88 -- reference` is empty: the Reference did not change after it.
- **The merge.** `r0549-gate0` was merged into `main` (`827c2318`, `--no-ff`) with no conflict. `main` differs from the verified `7e7d0f88` only in `COMPONENTS_ON_CORES_MILESTONE_STATE.md` and `NEXT_BENCH_SITTING.md`, which are documents and no build input. The verification therefore stands for `main`.
- **The shipped image.**
  - It was built from a clean clone of `827c2318` in `/home/francesco/aminds-build/r0549-freeze/shipped/`, given only the ROM and `-DAMINDS_IMAGE_NAME=r0549-shipped`, so it uses the default diskette `Wb13_1.adf`.
  - The configure prints `R0546 flip: ON, cut: ON, cal: OFF` and `R0542 cores: ON`. `check_rpi4_boot_image.sh` gives 41 PASS.
  - **It is the sat F *Workbench 1.3* image except its 13-character name** (7 bytes). With the name replaced back, `kernel8.img` and the ELF are byte-identical to the sat ones.
  - It is placed as `/home/francesco/aminds-target-images/kernel8-r0549-shipped.img`, **933,028 bytes, sha256 `2390fd8dd6268cc636d7c5849a006efd34071741bf781d79c90b5e67b6c4092f`**, with a fresh `SHA256SUMS`. The five sitting kernels and the old `SHA256SUMS` were removed; `fw-2026-10-06/` was kept.

## 5. The register at the freeze

- **R-BL-IDLE.** The **rule-1 half is CLOSED** by this release (`FROZEN_REFERENCE_MILESTONE_STATE.md`). The **rule-2 half (C-BL19) stays HELD**, with its owner and trigger unchanged.
- **R-SOTA-MUSIC-END: CLOSED.** On the board the music ends with the dancer, in his words.
- **R-CAPRI-LINE: unchanged.** It stays OPEN, waiting for his decision.
- **R-CAPRI-LEFTCOL: NEW** (2026-11-01). In *Capricorn One* the orange screen is cut on the left by one column of pixels. It is pre-existing by his account and not part of R0549. The owner is a research record, and the trigger is his answers on where in the demo it appears.
- **A3.6's two Reference comments: NEW row.** The owner is the next Reference correction.
- **The write test of the shipped machine: NEW row.** It is owed since R0549 moved the blitter's timing. The owner is the next sitting of the shipped image, if he wants it.

## 6. Deviations

- Gates 0, 1, 3, 4 and 5 ran on Opus 5.5 rather than Sonnet (rule 14; the session in force).
- Gate 3 ran before Gate 2 (N9, recorded in the Release Document).
- The run sheet asked for a write test that no kernel could perform. This is the session's defect, disclosed to him during the sitting, and he decided "test scrittura no".
