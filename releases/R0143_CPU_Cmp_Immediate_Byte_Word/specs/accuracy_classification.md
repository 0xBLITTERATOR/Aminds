# Accuracy Classification — R0143

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the two decoded forms
  (`CMP.B #imm,Dn`, `CMP.W #imm,Dn`). Result value (discarded, never
  stored), low-byte-only usage at byte width, CCR semantics (X never
  touched, N/Z/V/C computed at the narrow width), and `pc` advancement
  match real MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
