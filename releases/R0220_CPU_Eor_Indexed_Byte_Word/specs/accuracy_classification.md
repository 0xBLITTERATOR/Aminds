# Accuracy Classification — R0220

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the two decoded forms
  (`EOR.B Dn,(d8,An,Xn)`, `EOR.W Dn,(d8,An,Xn)`). Result value,
  brief-extension-word index decode, three-term effective-address
  computation, narrow-width isolation, CCR semantics (N/Z data-
  dependent on the narrow result, V/C unconditionally cleared, X
  untouched), and `pc` advancement (`+= 4`) match real MC68000
  behavior. The reversed source/destination role assignment (Dn is
  source, `<ea>` is destination) matches real MC68000 behavior — this
  is EOR's own only assembler syntax, not a simplification.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
