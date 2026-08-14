# Src — R0109

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_SUB_L_AW_DN_MASK`/`MATCH`
  constants and doc comment; "currently decoded" instruction list
  extended; entry-count comment updated to "two hundred and fourteen
  entries".
- `src/machine/am_cpu.c` — `handle_sub_l_aw_dn` (one new private
  handler, with no `read_address_register` call at all); one new
  `k_opcode_table` row.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, or
`CMakeLists.txt`.
