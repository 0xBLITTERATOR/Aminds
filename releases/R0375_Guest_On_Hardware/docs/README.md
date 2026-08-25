# R0375 — Documentation

## No new ADR

No architecture. R0362's guest, R0359's hostcall ABI and R0374's
execution environment all already existed; this release carries the
harness across the HAL boundary ADR-0008 drew, and the boundary holds.

The one thing worth recording is a brief that was right to insist: §5.1
called out that the harness's MEASURING half must be ported too, and
that is exactly the half easy to forget. Ported without it, R0375 would
have printed twenty lines of text and proved almost nothing.
