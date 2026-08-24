# R0368 — Source Changes

- `include/aminds/am_cpu.h` — 113 new opcode constant pairs (1 BTST,
  112 Scc), each documented with its derivation and the DBcc
  non-hazard.
- `src/machine/am_cpu.c` — 8 new timing cells; `handle_btst_dn_imm`;
  `resolve_scc` extended with a memory path through `ea_write` and a
  `scc_memory_cell` selector; 113 new dispatch rows.

No other source file is touched. `am_memory.*`, `am_machine.*` and
`am_status.h` show empty diffs.
