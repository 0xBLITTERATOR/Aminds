# R0381 — Source Changes

**None.** `git diff` on `src/` and `include/` is empty.

One diagnostic line was added to `tools/vecquery_frame.py` so that an
SR-diverging case reports its own opcode and initial SR - which is how
§2 established the brief's description of the divergence was backwards.
