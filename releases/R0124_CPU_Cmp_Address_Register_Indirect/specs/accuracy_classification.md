# Accuracy Classification — R0124

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the single decoded form
  (`CMP.L (An),Dn`). Result value (discarded, never stored), CCR
  semantics (X never touched, N/Z/V/C computed), and `pc` advancement
  match real MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
