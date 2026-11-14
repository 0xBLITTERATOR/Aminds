# R0557, Gate 5: the freeze, 2026-11-14

The session ran this freeze on Opus 5.5 (`claude-opus-5-5`). By default Gate 5 runs on Sonnet, so this is a deviation recorded under rule 14. Gates 0-3 ran on Sonnet, the Gate Model Policy default.

## 1. What the freeze rests on

- **The ratification.** ADR-0028 Amendment A1 was RATIFIED 2026-11-10: *"R0557: S1a a, S1b a, S1c a, S2 a, S3"*, then *"S3 b"*. The first sprite control fetch of the field is at line 25 on PAL and line 20 on NTSC (AHRM node0169), and C-17 is kept.
- **The State of the Art golden.** Gate 3 traced its lag in `q2a_lag_trace.txt`, and he accepted the golden: *"R0555: Q1 a, Q2 a; R0557 SOTA a"*.
- **Gate 3, host** (`gate3_implementation_notes.md`):
  - The new test `test_sprite_ctrl_line` ran 61 checks in both trees. Before the change, 18 of them failed; after it, all 61 pass.
  - The mutants M1-M8 are killed, and E1-E3 are equivalent with their reasons stated.
  - The Oracle holds at epsilon = 0 on the four titles.
  - A clean-clone `verify` of `284d2b0f` exits 0, with 33,354 PASS and no `[FAIL]` line. It covers the goldens and the re-anchored stages.
- **The tree.** The freeze head differs from `284d2b0f` only in documents, captures, `main`'s merge of R0555's freeze, and `tests/target/build_r0557_images.sh`. None of these is a build input of `verify`: `git diff --name-only` lists only `.md`, `.txt`, `.log` and `.out` files plus that script, which no CMake file or tool references.
- **Gate 4, board** (`tests/target/sitting_2026-11-14/`). The images were built from a clean clone of `7459e64b` (`r0557_images.txt`).

  | row | image | reading | his words |
  |---|---|---|---|
  | 1 | F *Spooky Town* | No `FATAL` or `WARNING`; `throttled` = 0; the flip is clean. Rule L does not hold, as at R0555: 33 of 74 windows are late, with 3,972 late fields; t = 30-50 is up to 0.46 s behind and t = 120 is 0.11 s behind. **New:** the credits, t = 305-350, are 29-101 ms behind at `ratio=100` with the ring above 1,850. Every sprite of the credits background is now fetched and shown, so there is more work (R-SPEED-SPOOKY, R0558). | *"OK kernel8-r0557-f-spooky.img. presenta solo i crepitii già rilevati in 555."* On the columns and the credits: *"SI"*. On the dark band: *"Si"* |
  | 2 | F *State of the Art* | Clean: `ratio=100` after t = 30, and the flip counters are 0 | *"ok riga 2"*; on music and picture together: *"si"* |
  | 3-6 | F *Capricorn One*, F *Workbench 1.3*, H x2 | **Not run, by his decision.** Asked *"ha senso rifare tuti questi riavii?"*, the session showed that *Capricorn One* is bit-identical to R0555, which was sat the same day, and that the other rows add nothing he can see. The board check of the three titles passes to R0558's sitting. | *"le salto"* |

## 2. What closes and what is new

- **Closed:**
  - **R-SPOOKY-CREDITS** (*"SI"*);
  - **R-SPOOKY-COLUMNS** (*"SI"*).
- **CC-21 is re-decided** by ADR-0028 A1. It holds a register row, and its trigger is kept: a primary statement of the exact line, or real-hardware evidence.
- **New rows:**
  - **R-DRIVE-MOTOROFF:** `am_drive.c` freezes the disk's rotation phase and track position at motor-off. This is a modelling convention, not hardware behaviour. It made *State of the Art*'s lag (Gate 3, `q2a_lag_trace.txt`).
  - **R-SPRITE-LASTLINE** (Gate 2 N3): both emulators suppress sprite DMA on the field's last line; the machine does not, and A1 does not propose it. Trigger: a sprite channel reaching VSTOP at the last line, or hardware evidence.
  - **R-SPOOKY-BAND:** the dark vertical band behind the skull. It is 36 lores pixels that no sprite covers, with all eight channels in use twice per line. It is probably the demo's design. He sees it: *"Si"*.
  - **R0557-BOARD:** rows 3-6, *"le salto"*. The three titles and the board Oracle pass to R0558's sitting.

## 3. Tag, merge and delivery

- **Tag:** `frozen-reference-r0557`, an annotated tag on `be2fe931`. That is the Gate 3 commit where the Reference's correction reached its final form, following the precedent of R0549, R0551 and R0556. `git diff be2fe931 HEAD -- reference` is empty.
- **The patch:** `reference/corrections/R0557_sprite_control_line.patch`, sha256 `e58ffb3a45cf45228ff6d7f863f30fb082cfdd7027ee9b3805cd545e9ab5f90d`.
- **The merge:** into `main` at this freeze.
- **The shipped image:** `kernel8-r0557-shipped.img`. It is this sitting's *Workbench 1.3* F image, identical except for the name, and replaces `kernel8-r0555-shipped.img`. The sitting images are removed.

## 4. Deviations

1. **The model:** Gate 5 ran on Opus (rule 14).
2. **The sitting was cut to rows 1-2** by his decision, not by a stop.
3. **Gate 3 used `pkill -f` once.** This is recorded as deviation 6 in the Gate 3 notes, and no effect was seen outside its own runs.
4. **Gate 3's commit message and spec table say 17 tests-first failures; 18 were measured.** The notes record 18.
