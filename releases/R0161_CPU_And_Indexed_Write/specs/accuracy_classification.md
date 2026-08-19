# Accuracy Classification — R0161

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the single decoded form
  (`AND.L Dn,(d8,An,Xn)`). Result value, extension-word-first
  read-modify-write ordering, brief-extension-word index-decode
  formula, CCR semantics (N/Z data-dependent, V/C unconditionally
  cleared, X untouched), and `pc` advancement match real MC68000
  behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
