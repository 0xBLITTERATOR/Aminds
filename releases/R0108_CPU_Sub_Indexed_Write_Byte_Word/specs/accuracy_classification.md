# Accuracy Classification — R0108

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the two decoded forms
  (`SUB.B Dn,(d8,An,Xn)`, `SUB.W Dn,(d8,An,Xn)`). Result value, the
  three-term effective-address sum, the narrow read-modify-write
  shape, CCR semantics, and `pc` advancement match real MC68000
  behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
- **Scale-factor accurate:** N/A — the plain MC68000 has no scale
  factor (a 68020+ feature); bits 10-8 of the extension word are
  always zero on this project's own reference CPU.
