# Accuracy Classification — R0158

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the two decoded forms
  (`AND.B (d16,An),Dn`, `AND.W (d16,An),Dn`). Result value,
  extension-word-first ordering with sign extension, CCR semantics
  (N/Z data-dependent, V/C unconditionally cleared, X untouched), and
  `pc` advancement match real MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
