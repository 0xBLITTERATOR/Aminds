# Accuracy Classification — R0114

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the single decoded form
  (`SUB.L Dn,(xxx).L`). Result value, the direct (non-sign-extended)
  32-bit address, the read-modify-write shape, CCR semantics, and `pc`
  advancement match real MC68000 behavior.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
