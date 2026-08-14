# Src — R0102

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_SUB_B_DN_DI_MASK`/`MATCH`
  and `AM_CPU_OPCODE_SUB_W_DN_DI_MASK`/`MATCH` constants and doc
  comment; "currently decoded" instruction list extended; entry-count
  comment updated to "two hundred and three entries".
- `src/machine/am_cpu.c` — `handle_sub_b_dn_di`, `handle_sub_w_dn_di`
  (two new private handlers, reusing `read_address_register`
  unchanged for the base role); two new `k_opcode_table` rows.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, or `include/aminds/am_memory.h`/`.c`.
