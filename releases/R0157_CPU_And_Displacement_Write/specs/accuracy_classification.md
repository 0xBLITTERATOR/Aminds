# Accuracy Classification — R0157

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the single decoded form
  (`AND.L Dn,(d16,An)`). Result value, extension-word-first
  read-modify-write ordering with sign extension, CCR semantics (N/Z
  data-dependent, V/C unconditionally cleared, X untouched), and `pc`
  advancement match real MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
