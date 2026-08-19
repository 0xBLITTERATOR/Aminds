# Accuracy Classification — R0175

- **Cycle-accurate:** No. This Release does not model bus cycles, wait
  states, or prefetch timing. `pc` advancement is instruction-width-
  accurate (6 bytes: opcode word + two 16-bit immediate extension
  words), not cycle-timed.
- **Functionally accurate:** Yes, for the single decoded form
  (`AND.L #imm,Dn`). Result value, CCR semantics (N/Z data-dependent,
  V/C unconditionally cleared, X untouched), and `pc` advancement match
  real MC68000 behavior. The absence of a write direction also matches
  real MC68000 behavior — an immediate value is not semantically
  well-formed as a destination.
- **Address-error accurate:** No. Unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable — interim flat Memory model,
  as in all prior Releases.
