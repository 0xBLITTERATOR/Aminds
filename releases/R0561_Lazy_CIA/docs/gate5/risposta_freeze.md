# R0561: Francesco's answer to the freeze question (2026-12-08), word for word

The question as put, with its options, is `domanda_freeze.txt`. A fresh agent checked it first, in `question_check_freeze.txt`. The check found 16 claims TRUE, 4 LOOSE, 1 with no source and 0 FALSE. The corrections are applied in the question as put; one omission is rejected as a checker error.

**Answer:** "a: congela e unisci (Recommended)"

## What follows from it

These are option a's own words:
- R0561 merges into main.
- A full verify runs on a clean clone, about 2 hours.
- The freeze records are written.
- The shipped image becomes kernel8-r0561-shipped, the same bytes as the sat kernel8-r0561-f, with its config.txt. The first rollback becomes kernel8-r0582-shipped.
- check_cck_structure's base moves to the sat image, as at R0582.
- No Frozen Reference correction.
- The gain stays an estimate.
- Then R0583 rebases onto R0561, and its image will contain R0561.
