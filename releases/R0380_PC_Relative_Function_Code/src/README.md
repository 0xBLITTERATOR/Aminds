# R0380 — Source Changes

**None.** `git diff` on `src/` and `include/` is empty.

One line was added to `tools/vecquery_frame.py`, so that a diverging
case can report its own opcode and the addressing mode can be counted
rather than assumed. That is how §4 established the divergence is
confined to `(d16,PC)` and `(d8,PC,Xn)` and nothing else.
