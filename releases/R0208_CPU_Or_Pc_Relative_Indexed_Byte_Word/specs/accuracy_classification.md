# Accuracy Classification — R0208

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the two decoded forms
  (`OR.B (d8,PC,Xn),Dn`, `OR.W (d8,PC,Xn),Dn`). Result value,
  three-term-sum effective address computation (`pc+2` base,
  sign-extended index, sign-extended 8-bit displacement),
  partial-width write with upper bits preserved, CCR semantics (N/Z
  data-dependent, V/C unconditionally cleared, X untouched), and `pc`
  advancement (`+= 4`) match real MC68000 behavior. The absence of a
  write direction also matches real MC68000 behavior — this is a
  hardware restriction, not an implementation gap.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
