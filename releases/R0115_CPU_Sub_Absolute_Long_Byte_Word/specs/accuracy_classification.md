# Accuracy Classification — R0115

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the two decoded forms
  (`SUB.B (xxx).L,Dn`, `SUB.W (xxx).L,Dn`). Result value, the direct
  (non-sign-extended) 32-bit address, genuine narrow reads, CCR
  semantics, and `pc` advancement match real MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
