# Src — R0108

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_SUB_B_DN_IX_MASK`/`MATCH`
  and `AM_CPU_OPCODE_SUB_W_DN_IX_MASK`/`MATCH` constants and doc
  comment; "currently decoded" instruction list extended; entry-count
  comment updated to "two hundred and thirteen entries".
- `src/machine/am_cpu.c` — `handle_sub_b_dn_ix`, `handle_sub_w_dn_ix`
  (two new private handlers, each combining R0106's own extension-
  word-first read-modify-write ordering with R0090's own narrow-width
  write-direction shape); two new `k_opcode_table` rows.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, or
`CMakeLists.txt`.
