# Accuracy Classification — R0192

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the two decoded forms
  (`OR.B Dn,(d16,An)`, `OR.W Dn,(d16,An)`). Result value, extension-
  word-first read-modify-write ordering with correct sign extension,
  CCR semantics (N/Z data-dependent, V/C unconditionally cleared, X
  untouched), and `pc` advancement match real MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
