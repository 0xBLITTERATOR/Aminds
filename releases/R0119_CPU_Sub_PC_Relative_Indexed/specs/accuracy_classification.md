# Accuracy Classification — R0119

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the single decoded form
  (`SUB.L (d8,PC,Xn),Dn`). Result value, the `pc+2`-as-base address
  formula combined with index-register decoding, CCR semantics, and
  `pc` advancement match real MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
