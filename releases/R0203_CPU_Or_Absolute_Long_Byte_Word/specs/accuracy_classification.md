# Accuracy Classification — R0203

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the two decoded forms
  (`OR.B (xxx).L,Dn`, `OR.W (xxx).L,Dn`). Result value, absence of
  sign-extension for the 32-bit absolute address, partial-width write
  with upper bits preserved, CCR semantics (N/Z data-dependent, V/C
  unconditionally cleared, X untouched), and `pc` advancement match
  real MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
