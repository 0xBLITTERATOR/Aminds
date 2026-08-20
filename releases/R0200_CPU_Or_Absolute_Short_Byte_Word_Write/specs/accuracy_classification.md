# Accuracy Classification — R0200

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the two decoded forms
  (`OR.B Dn,(xxx).W`, `OR.W Dn,(xxx).W`). Result value, sign-
  extension of the 16-bit absolute address to 32 bits, extension-
  word-first read-modify-write ordering, CCR semantics (N/Z data-
  dependent, V/C unconditionally cleared, X untouched), and `pc`
  advancement match real MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
