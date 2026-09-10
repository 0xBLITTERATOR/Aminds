# R0450 — Gate 4 (host) result, 2026-09-10

**Verdict:** every pre-declared oracle holds. The three single-correction
rejection runs end on the white screen. The amended library draws the hand
and enables the display during frame 394. No golden was regenerated.
Wall-clock figures are `MEASURED ON QEMU/M1` and none is a claim.
Bare-Metal Target Validation (acceptance 4) is Francesco's.

The branch is at base `1a6a19a1`, and every figure below is for it unless
§6 says otherwise. Evidence is under `tests/host/`.

## 1. Exactness

| oracle | reading | verdict |
|---|---|---|
| `verify`, default configuration | exit 0; **28,761 PASS, 0 FAIL** (main: 28,694; +67 = the new suite's 65 checks plus the 2 structural clauses. Every other PASS line is identical except the 4 re-worded `test_blitter` messages) | PASS |
| `verify`, `CMAKE_BUILD_TYPE=Release` | exit 0; 28,761 PASS, 0 FAIL | PASS |
| `test_blitter_line_kickstart` | 65/65. All 28 ROM programs are exact over all 512 KB, with 0 bits wrong across 672 visible pixel changes. #27/#28 and #33/#34 are marked as asserting C-BL4 | PASS |
| `check_blitter_structure.sh` | 7/7, including (6) and (7); both new clauses fail on main's source | PASS |
| D11's listing oracles | `test_blitter` with its **unchanged** source prints byte-identical output on main's library and the amended one | PASS |
| goldens | none touched (`git diff` over `tests/*/frozen` is empty); audio, serial and Denise quiescence goldens and the three Denise trace goldens all reproduce inside `verify` | PASS |
| busy68k / busyreal68k | **134,784,170 CCK, 26,885,971 steps**, all 20 line records equal to the golden's | PASS |
| timed68k (rulez) | **134,782,603 CCK, 26,916,013 steps**, all 20 line records equal to the golden's; output equal to main's | PASS |
| "the frozen guests draw no lines", run rather than assumed | a counting wrapper on `am68k_timed_check`: busy and busy_real make 20 custom writes and **0 blitter writes**; rulez makes 0 custom writes | PASS |
| `sizeof(am_machine_t)` | 1,320,176 on the host; the aarch64 `_Static_assert` compiles | PASS |
| no heap | `check_no_dynamic_allocation.sh` PASS | PASS |

One side note, not a finding of this release: `rulez68k.golden`'s summary line
still reads 134,782,605. That is the pre-R0425 figure
(`CUSTOM_CHIPSET_MILESTONE_STATE.md:815` records 605 → 603), and no target
compares that line. Left as it is: goldens are never regenerated.

## 2. The rejection, shown (A1.5 / R-2)

`research/Historical_Boot_Readiness/tools/ks_gated.c`, unmodified (it is
identical to main's), ran 520 frames on each library with the ROM read in
place. The scratch libraries were built from copies of `src/machine`
outside the tree; their one-edit diffs are committed.

| library | frame 520 | final frame |
|---|---|---|
| neither (main) | `dmacon=02D0`, COLOR00/01 `FFF`/`FFF` | all white (the only non-white pixels are the 4-pixel blanking column at x 908–911, present in every frame) |
| START correction only | `dmacon=02D0`, `FFF`/`FFF` | all white, the same |
| D correction only | `dmacon=02D0`, `FFF`/`FFF` | all white, the same |

All three end on the white screen, as A1.5 and the attempt-2 reviewer
expected. Files: `gate4_rejection_{neither,start_only,d_only}_ks_gated_520fr.log`,
`…_fr520_last.png`, `…_scratch.diff`.

## 3. End to end

The same instrument on the amended library:

- **Frame 400:** `dmacon=03D0`, `color1=000`. BPLEN is on and strap's
  palette is written. Frame 375 still read `02D0`/`FFF`.
- **Frame 394:** runs stopped at frames 388 and 390–396 show the display
  enabled during this frame (393: `02D0`; 394: `03D0`), matching R0449's ≈394.
- **Frame 520:** `gate4_end_to_end_amended_fr520_hand.png` shows the hand in
  four colours (white `FFF`, blue `77C`, black `000`, grey `BBB`). The
  outline is closed and the fills are contained. The label is upside down,
  which Francesco ruled faithful.

"Complete hand" means only that. No reference image exists, and two pixels
rest on C-BL4.

## 4. Cross builds (`src/hal/rpi4`, toolchain file)

| build | main `1a6a19a1` | branch | warnings |
|---|---|---|---|
| default | 528,152 B (sha `44c24df8…`, as R0448) | 528,200 B | the same four pre-existing `freestanding.c:113` warnings, **identical sets** |
| `-DAMINDS_ENGINE_PROFILE=ON` | 531,356 B (`b8fdb463…`) | 531,452 B | **identical sets** |

## 5. Timing

Not measured, and not required by the brief. The hot-path change is one
assignment per LINE BLTSIZE, plus one `blt_modulo` call fewer per LINE
vertical step. Nothing else runs differently, and the frozen guests make no
blitter writes.

## 6. Integration note

`main` advanced to `440be73d` (R0453) during this Gate.
`git merge-tree` shows a clean merge, and the two change sets touch no file
in common. The merged tree was built in scratch, not committed:

- `verify` is green with 28,761 PASS and 0 FAIL.
- Both cross builds are clean: 530,416 B default and 532,348 B profile.
  Their warning sets are identical to `440be73d`'s.

This is not the Gate 5 merge, which remains a separate step.

## 7. Deviations

- **The suite's per-program figures are delta counts**, not the reviewer's
  final-plane counts (`gate3_notes.md` D-2). The ADR's numbers 351, the tie
  pixels and 28/14 reproduce exactly.
- **Two `verify` echo-line breakages** in the suite's first two runs were
  test-authoring bugs, fixed and recorded (`gate3_notes.md` §7).
- Nothing in the specification was adjusted.
