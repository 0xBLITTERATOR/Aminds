# Accuracy Classification — R0219

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the one decoded form
  (`EOR.L Dn,(d8,An,Xn)`). Result value, brief-extension-word index
  decode (An/Dn selector, register, word/long width, 8-bit
  displacement), three-term effective-address computation, CCR
  semantics (N/Z data-dependent, V/C unconditionally cleared, X
  untouched), and `pc` advancement (`+= 4`) match real MC68000
  behavior. The reversed source/destination role assignment (Dn is
  source, `<ea>` is destination) matches real MC68000 behavior — this
  is EOR's own only assembler syntax, not a simplification.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
