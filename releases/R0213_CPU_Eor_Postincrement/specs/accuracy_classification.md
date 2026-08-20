# Accuracy Classification — R0213

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the one decoded form
  (`EOR.L Dn,(An)+`). Result value, read-modify-write ordering at the
  pre-increment address, the post-write-only auto-increment of 4, CCR
  semantics (N/Z data-dependent, V/C unconditionally cleared, X
  untouched), and `pc` advancement (`+= 2`) match real MC68000
  behavior. The reversed source/destination role assignment (Dn is
  source, `<ea>` is destination) matches real MC68000 behavior — this
  is EOR's own only assembler syntax, not a simplification.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
