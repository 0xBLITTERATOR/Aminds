# Accuracy Classification — R0113

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the single decoded form
  (`SUB.L (xxx).L,Dn`). Result value, the direct (non-sign-extended)
  32-bit address, CCR semantics, and `pc` advancement match real
  MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
