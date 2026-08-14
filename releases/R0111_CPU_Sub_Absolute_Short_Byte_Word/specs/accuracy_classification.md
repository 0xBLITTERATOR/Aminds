# Accuracy Classification — R0111

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the two decoded forms
  (`SUB.B (xxx).W,Dn`, `SUB.W (xxx).W,Dn`). Result value, sign-
  extension of the extension word, genuine narrow reads, CCR
  semantics, and `pc` advancement match real MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
