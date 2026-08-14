# Src — R0097

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_SUB_B_PD_DN_MASK`/`MATCH`
  and `AM_CPU_OPCODE_SUB_W_PD_DN_MASK`/`MATCH` constants and doc
  comment; "currently decoded" instruction list extended; entry-count
  comment updated to "one hundred and ninety-five entries".
- `src/machine/am_cpu.c` — `handle_sub_b_pd_dn`, `handle_sub_w_pd_dn`
  (two new private handlers, reusing `read_address_register`/
  `write_address_register`/`predecrement_byte_amount` unchanged); two
  new `k_opcode_table` rows.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, or `include/aminds/am_memory.h`/`.c`.
