# Accuracy Classification — R0172

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the one decoded form
  (`AND.L (d16,PC),Dn`). Result value, `pc+2`-relative effective
  address computation with sign-extended displacement, CCR semantics
  (N/Z data-dependent, V/C unconditionally cleared, X untouched), and
  `pc` advancement (`+= 4`) match real MC68000 behavior. The absence of
  a write direction also matches real MC68000 behavior — this is a
  hardware restriction, not an implementation gap.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
