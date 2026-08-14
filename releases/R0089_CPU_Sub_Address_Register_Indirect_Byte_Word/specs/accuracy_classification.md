# Accuracy Classification — R0089

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for both decoded forms
  (`SUB.B (An),Dn`, `SUB.W (An),Dn`). Result value, CCR semantics, and
  `pc` advancement match real MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
