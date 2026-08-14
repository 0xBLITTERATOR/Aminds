# Accuracy Classification — R0103

- **Cycle-accurate:** No — unaffected, this Release changes no timing
  behavior (there is none to change).
- **Functionally accurate:** N/A — this Release changes no instruction
  semantics whatsoever. It is a pure C-level signature refactor.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.

This Release's own "accuracy" is measured differently from every
addressing-mode Release: the acceptance criterion is that behavior is
IDENTICAL before and after, verified by an unchanged total check count
across the full pre-existing test suite.
