# Accuracy Classification — R0125

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the two decoded forms
  (`CMP.B (An),Dn`, `CMP.W (An),Dn`). Result value (discarded, never
  stored), CCR semantics (X never touched, N/Z/V/C computed at the
  narrow width), and `pc` advancement match real MC68000 behavior at
  both sizes.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
