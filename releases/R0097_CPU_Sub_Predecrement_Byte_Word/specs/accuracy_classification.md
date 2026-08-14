# Accuracy Classification — R0097

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the two decoded forms
  (`SUB.B -(An),Dn`, `SUB.W -(An),Dn`). Result value, decrement-before-
  access ordering, the A7 byte-size predecrement exception, CCR
  semantics, and `pc` advancement match real MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
