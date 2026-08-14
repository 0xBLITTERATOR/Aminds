# Src — R0107

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_SUB_B_IX_DN_MASK`/`MATCH`
  and `AM_CPU_OPCODE_SUB_W_IX_DN_MASK`/`MATCH` constants and doc
  comment; "currently decoded" instruction list extended; entry-count
  comment updated to "two hundred and eleven entries".
- `src/machine/am_cpu.c` — `handle_sub_b_ix_dn`, `handle_sub_w_ix_dn`
  (two new private handlers, each combining R0105's own Indexed
  address-computation machinery with R0089's own narrow-read shape);
  two new `k_opcode_table` rows.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, or
`CMakeLists.txt`.
