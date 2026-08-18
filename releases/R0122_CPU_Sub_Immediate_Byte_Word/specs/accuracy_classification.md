# Accuracy Classification — R0122

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the two decoded forms
  (`SUB.B #imm,Dn`, `SUB.W #imm,Dn`). Result value, CCR semantics, and
  `pc` advancement match real MC68000 behavior at both sizes.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
