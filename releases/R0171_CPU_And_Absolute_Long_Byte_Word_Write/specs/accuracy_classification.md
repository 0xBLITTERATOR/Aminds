# Accuracy Classification — R0171

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the two decoded forms
  (`AND.B Dn,(xxx).L`, `AND.W Dn,(xxx).L`). Result value, single
  big-endian 32-bit address read (no sign-extension at any size),
  extension-word-first read-modify-write ordering, CCR semantics (N/Z
  data-dependent, V/C unconditionally cleared, X untouched), and `pc`
  advancement (`+= 6`) match real MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
