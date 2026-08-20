# Accuracy Classification — R0209

- **Cycle-accurate:** No.
- **Functionally accurate:** Yes, for the one decoded form
  (`OR.L #imm,Dn`). Result value, direct 32-bit immediate read (no
  effective-address computation), CCR semantics (N/Z data-dependent,
  V/C unconditionally cleared, X untouched), and `pc` advancement
  (`+= 6`) match real MC68000 behavior. The absence of a write
  direction also matches real MC68000 behavior — this is a hardware
  restriction (an immediate value has no address to write back to),
  not an implementation gap.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
