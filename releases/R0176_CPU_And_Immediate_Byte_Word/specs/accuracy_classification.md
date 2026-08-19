# Accuracy Classification — R0176

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for both decoded forms
  (`AND.B #imm,Dn`, `AND.W #imm,Dn`). Result value, the byte-size
  16-bit-read-then-mask quirk, CCR semantics (N/Z data-dependent, V/C
  unconditionally cleared, X untouched), and `pc` advancement (`+= 4`
  at both sizes) match real MC68000 behavior. With this Release, AND's
  own addressing-mode surface is 100% complete — all ten mechanisms,
  every size each supports.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
