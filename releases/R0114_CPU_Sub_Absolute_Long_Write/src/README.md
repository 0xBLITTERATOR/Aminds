# Src — R0114

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_SUB_L_DN_AL_MASK`/`MATCH`
  constants and doc comment; "currently decoded" instruction list
  extended; entry-count comment updated to "two hundred and
  twenty-one entries".
- `src/machine/am_cpu.c` — `handle_sub_l_dn_al` (one new private
  handler, with a single `am_memory_read32` call for the address, no
  `read_address_register` call at all); one new `k_opcode_table` row.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, or
`CMakeLists.txt`.
