# Accuracy Classification — R0102

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the two decoded forms
  (`SUB.B Dn,(d16,An)`, `SUB.W Dn,(d16,An)`). Result value,
  sign-extension of the displacement, write-back ordering, CCR
  semantics, and `pc` advancement match real MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
