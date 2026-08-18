# Accuracy Classification — R0139

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the two decoded forms
  (`CMP.B (d16,PC),Dn`, `CMP.W (d16,PC),Dn`). Result value (discarded,
  never stored), the `pc+2` base and sign-extended displacement, CCR
  semantics (X never touched, N/Z/V/C computed at the narrow width),
  and `pc` advancement match real MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
