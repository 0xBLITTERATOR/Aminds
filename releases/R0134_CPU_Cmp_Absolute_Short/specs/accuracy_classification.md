# Accuracy Classification — R0134

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the single decoded form
  (`CMP.L (xxx).W,Dn`). Result value (discarded, never stored),
  sign-extension of the 16-bit absolute address, CCR semantics (X
  never touched, N/Z/V/C computed), and `pc` advancement match real
  MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
