# R0387 — Source Changes

- `include/aminds/am_cpu.h` — two constant pairs, carrying the §6.3.6
  and Table 6-2 quotations, the entry-cost derivation and its
  corroboration, and the enumeration proving zero prior claim on either
  line.
- `src/machine/am_cpu.c` — `handle_line_a`, `handle_line_f`, two
  dispatch rows, and vectors 10/11 added to
  `timing_exception_entry_cell` with the derived-convention comment at
  the cell itself.
- `tests/vectors/am68k_vectors.c` — `MAX_RAM` 64 → 256, and every
  parse-failure path now counts into an unconditionally printed
  `cases UNPARSED (dropped)` line.
