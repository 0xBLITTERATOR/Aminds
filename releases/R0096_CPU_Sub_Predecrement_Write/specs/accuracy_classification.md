# Accuracy Classification — R0096

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the single decoded form
  (`SUB.L Dn,-(An)`). Result value, decrement-before-access ordering,
  write-back-only-on-success ordering, CCR semantics, and `pc`
  advancement match real MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
