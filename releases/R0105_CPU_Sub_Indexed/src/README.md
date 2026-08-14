# Src — R0105

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_SUB_L_IX_DN_MASK`/`MATCH`
  constants and doc comment; "currently decoded" instruction list
  extended; entry-count comment updated to "two hundred and eight
  entries".
- `src/machine/am_cpu.c` — `handle_sub_l_ix_dn` (one new private
  handler, reusing `read_address_register` unchanged for both the base
  and index roles); one new `k_opcode_table` row.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, or `include/aminds/am_memory.h`/`.c`.
