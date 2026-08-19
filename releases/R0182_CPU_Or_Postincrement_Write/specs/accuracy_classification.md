# Accuracy Classification — R0182

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the single decoded form
  (`OR.L Dn,(An)+`). Result value, read-modify-write-then-increment
  ordering, CCR semantics (N/Z data-dependent, V/C unconditionally
  cleared, X untouched), and `pc` advancement match real MC68000
  behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
