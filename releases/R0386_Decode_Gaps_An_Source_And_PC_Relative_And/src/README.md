# R0386 — Source Changes

- `include/aminds/am_cpu.h` — five constant pairs, each documenting its
  derivation and, for the An-source three, the byte exclusion quoted from
  the manual and the ADDA/SUBA/CMPA distinction.
- `src/machine/am_cpu.c` — five timing cells, five handlers, five
  dispatch rows.
- `tests/vectors/am68k_frames.c` — `REFUSED` now names the opcode, so a
  decode gap can be closed by what it actually contains rather than by a
  family count. That is how §1.2's gap turned out to be two rows.
