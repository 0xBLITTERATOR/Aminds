# Accuracy Classification — R0155

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the two decoded forms
  (`AND.B Dn,-(An)`, `AND.W Dn,-(An)`). Result value, decrement-then-
  read-modify-write ordering (including the A7 byte-size stack-
  alignment exception, re-confirmed for the write direction), CCR
  semantics (N/Z data-dependent, V/C unconditionally cleared, X
  untouched), and `pc` advancement match real MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
