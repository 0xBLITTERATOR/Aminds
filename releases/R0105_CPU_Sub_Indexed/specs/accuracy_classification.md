# Accuracy Classification — R0105

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the single decoded form
  (`SUB.L (d8,An,Xn),Dn`). Result value, the three-term effective-
  address sum, index sign-extension per its own size bit, CCR
  semantics, and `pc` advancement match real MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
- **Scale-factor accurate:** N/A — the plain MC68000 has no scale
  factor (a 68020+ feature); bits 10-8 of the extension word are
  always zero on this project's own reference CPU.
