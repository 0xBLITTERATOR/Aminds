# R0378 — Source Changes

**None.** `git diff` on `src/` and `include/` is empty, exactly as
R0371's was.

New under `tests/` and `tools/`:
- `tests/vectors/am68k_frames.c` — emits this CPU's own frame.
- `tools/vecquery_frame.py` — the word-by-word comparison.
- `tools/frame_sweep.sh` — the whole-corpus driver.
- `CMakeLists.txt` — one guarded target, outside `verify` for the same
  permanent reason as `am68k_vectors`: the corpus is not committed.
