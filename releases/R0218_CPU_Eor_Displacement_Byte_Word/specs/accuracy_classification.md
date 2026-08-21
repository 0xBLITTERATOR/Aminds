# Accuracy Classification — R0218

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the two decoded forms
  (`EOR.B Dn,(d16,An)`, `EOR.W Dn,(d16,An)`). Result value,
  extension-word-first read-modify-write ordering, sign-extension of
  the 16-bit displacement, narrow-width isolation (adjacent bytes
  untouched), CCR semantics (N/Z data-dependent on the narrow result,
  V/C unconditionally cleared, X untouched), and `pc` advancement
  (`+= 4`) match real MC68000 behavior. The reversed source/destination
  role assignment (Dn is source, `<ea>` is destination) matches real
  MC68000 behavior — this is EOR's own only assembler syntax, not a
  simplification.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
