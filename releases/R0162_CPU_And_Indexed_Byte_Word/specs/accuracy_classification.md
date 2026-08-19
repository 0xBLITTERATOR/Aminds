# Accuracy Classification — R0162

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the two decoded forms
  (`AND.B (d8,An,Xn),Dn`, `AND.W (d8,An,Xn),Dn`). Result value,
  extension-word-first read ordering, brief-extension-word
  index-decode formula, partial-width write with upper bits
  preserved, CCR semantics (N/Z data-dependent, V/C unconditionally
  cleared, X untouched), and `pc` advancement match real MC68000
  behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
