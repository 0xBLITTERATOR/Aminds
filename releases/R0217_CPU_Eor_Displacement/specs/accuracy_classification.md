# Accuracy Classification — R0217

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the one decoded form
  (`EOR.L Dn,(d16,An)`). Result value, extension-word-first
  read-modify-write ordering, sign-extension of the 16-bit
  displacement, CCR semantics (N/Z data-dependent, V/C unconditionally
  cleared, X untouched), and `pc` advancement (`+= 4`) match real
  MC68000 behavior. The reversed source/destination role assignment
  (Dn is source, `<ea>` is destination) matches real MC68000 behavior
  — this is EOR's own only assembler syntax, not a simplification.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
