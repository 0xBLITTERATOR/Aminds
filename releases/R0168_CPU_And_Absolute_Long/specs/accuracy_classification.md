# Accuracy Classification — R0168

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the single decoded form
  (`AND.L (xxx).L,Dn`). Result value, single big-endian 32-bit address
  read (no sign-extension), CCR semantics (N/Z data-dependent, V/C
  unconditionally cleared, X untouched), and `pc` advancement (`+= 6`)
  match real MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
