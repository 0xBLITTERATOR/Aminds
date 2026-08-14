# Src — R0111

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_SUB_B_AW_DN_MASK`/`MATCH`
  and `AM_CPU_OPCODE_SUB_W_AW_DN_MASK`/`MATCH` constants and doc
  comment; "currently decoded" instruction list extended; entry-count
  comment updated to "two hundred and seventeen entries".
- `src/machine/am_cpu.c` — `handle_sub_b_aw_dn`, `handle_sub_w_aw_dn`
  (two new private handlers, each combining R0109's own no-base-
  register address computation with R0089's own narrow-read shape);
  two new `k_opcode_table` rows.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, or
`CMakeLists.txt`.
