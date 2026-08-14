# Src — R0101

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_SUB_B_DI_DN_MASK`/`MATCH`
  and `AM_CPU_OPCODE_SUB_W_DI_DN_MASK`/`MATCH` constants and doc
  comment; "currently decoded" instruction list extended; entry-count
  comment updated to "two hundred and one entries".
- `src/machine/am_cpu.c` — `handle_sub_b_di_dn`, `handle_sub_w_di_dn`
  (two new private handlers, reusing `read_address_register`
  unchanged for the base role); two new `k_opcode_table` rows.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, or `include/aminds/am_memory.h`/`.c`.
