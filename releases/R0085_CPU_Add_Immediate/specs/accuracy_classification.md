# Accuracy Classification — R0085

Per the Manifest's accuracy classification scheme (as applied
consistently since R0001):

- **Cycle-accurate:** No. This Release does not model bus cycles,
  wait states, or prefetch timing. `pc` advancement is instruction-
  width-accurate (6 bytes: opcode word + two 16-bit immediate
  extension words), not cycle-timed.
- **Functionally accurate:** Yes, for the single decoded form
  (`ADD.L #imm,Dn`). Result value, CCR (N Z V C X) semantics, and
  `pc` advancement match the real MC68000's own documented behavior
  for this addressing mode and size.
- **Address-error accurate:** No. Odd-address/odd-`pc` checking
  remains out of scope, unchanged since R0003/R0004.
- **Bus-width accurate:** Not applicable to this Release's own scope —
  the interim flat Memory model (`AM_MEMORY_INTERIM_SIZE`) is used
  throughout, as in all prior Releases; the real 68000's 16-MB/24-bit
  address bus is deferred to a future Memory System milestone.
