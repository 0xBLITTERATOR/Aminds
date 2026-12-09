# R0583: Francesco's answer to the freeze question (2026-12-09), word for word

The question as put, with its options, is `domanda_freeze.txt`. A fresh agent checked it first, in `question_check_freeze.txt`: 17 claims TRUE, 3 LOOSE, 0 FALSE, 0 with no source. The corrections are applied in the question as put.

**Answer:** "a: congela e unisci (Recommended)"

## What follows from it

These are option a's own words:
- R0583 merges into main.
- A full verify runs on a clean clone, about 2 h 15.
- The freeze records are written.
- The shipped image becomes kernel8-r0583-shipped, rebuilt from main. It must give the same bytes as the sat kernel8-r0583-f. It comes with its config.txt.
- The first rollback becomes kernel8-r0561-shipped.
- NEON is on by default on the board: sprites on core 1, Paula on core 0.
- check_cck_structure's base moves to the sat image. It already reads SAME, so this is an update.
- No Frozen Reference correction.
- No Gate 3 finding blocks the freeze.
