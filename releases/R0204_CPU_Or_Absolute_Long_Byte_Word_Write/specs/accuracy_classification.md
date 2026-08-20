# Accuracy Classification — R0204

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the two decoded forms
  (`OR.B Dn,(xxx).L`, `OR.W Dn,(xxx).L`). Result value, absence of
  sign-extension for the 32-bit absolute address, read-modify-write
  ordering, CCR semantics (N/Z data-dependent, V/C unconditionally
  cleared, X untouched), and `pc` advancement match real MC68000
  behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
