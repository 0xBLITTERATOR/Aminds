# Accuracy Classification — R0166

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the two decoded forms
  (`AND.B (xxx).W,Dn`, `AND.W (xxx).W,Dn`). Result value, sign-
  extension of the 16-bit absolute address to 32 bits, partial-width
  write with upper bits preserved, CCR semantics (N/Z data-dependent,
  V/C unconditionally cleared, X untouched), and `pc` advancement
  match real MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
