# Accuracy Classification — R0224

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the two decoded forms
  (`EOR.B Dn,(xxx).L`, `EOR.W Dn,(xxx).L`). Result value, the single
  32-bit no-sign-extension address read, narrow-width isolation, CCR
  semantics (N/Z data-dependent on the narrow result, V/C
  unconditionally cleared, X untouched), and `pc` advancement (`+= 6`)
  match real MC68000 behavior. The reversed source/destination role
  assignment (Dn is source, `<ea>` is destination) matches real
  MC68000 behavior — this is EOR's own only assembler syntax, not a
  simplification.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.

With this Release, EOR's own entire addressing-mode surface reaches
the same accuracy posture as every other completed mnemonic in this
project: functionally accurate for every implemented form, not
cycle-accurate, not address-error accurate, and bus-width accuracy not
applicable under the interim flat Memory model.
