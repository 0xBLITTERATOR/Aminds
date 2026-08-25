# R0385 — Source Changes

**None.** `git diff` on `src/` and `include/` is empty.

`tools/vecquery_frame.py` replaces the unused `a7_of` helper with
`privilege_switched`, which is counted and printed;
`tools/frame_sweep.sh` carries the new line into the aggregate.
