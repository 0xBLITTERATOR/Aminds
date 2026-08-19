# Accuracy Classification — R0147

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the two decoded forms
  (`AND.B Dn,(An)`, `AND.W Dn,(An)`). Result value, read-modify-write
  ordering, adjacent-byte non-clobbering, CCR semantics (N/Z
  data-dependent at the narrow width, V/C unconditionally cleared, X
  untouched), and `pc` advancement match real MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
