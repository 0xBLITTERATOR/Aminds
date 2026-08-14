# Accuracy Classification — R0086

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for both decoded forms
  (`ADD.B #imm,Dn`, `ADD.W #imm,Dn`). Result value, CCR semantics, and
  `pc` advancement match real MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
