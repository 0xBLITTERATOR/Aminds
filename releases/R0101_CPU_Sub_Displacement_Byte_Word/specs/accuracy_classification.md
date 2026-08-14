# Accuracy Classification — R0101

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the two decoded forms
  (`SUB.B (d16,An),Dn`, `SUB.W (d16,An),Dn`). Result value,
  sign-extension of the displacement, CCR semantics, and `pc`
  advancement match real MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
