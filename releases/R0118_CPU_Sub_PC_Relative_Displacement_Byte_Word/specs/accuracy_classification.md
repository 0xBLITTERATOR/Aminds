# Accuracy Classification — R0118

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the two decoded forms
  (`SUB.B (d16,PC),Dn`, `SUB.W (d16,PC),Dn`). Result value, the
  `pc+2`-as-base address formula, destination-upper-bits preservation,
  CCR semantics, and `pc` advancement all match real MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
