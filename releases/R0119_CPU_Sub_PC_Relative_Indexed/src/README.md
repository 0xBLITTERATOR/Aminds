# Src — R0119

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_SUB_L_PCIX_DN_MASK`/
  `MATCH` constants and doc comment; "currently decoded" instruction
  list extended; entry-count comment updated to "two hundred and
  twenty-nine entries".
- `src/machine/am_cpu.c` — `handle_sub_l_pcix_dn` (one new private
  handler, combining R0105's own index-decode machinery with R0117's
  own `cpu->pc + 2` base machinery); one new `k_opcode_table` row.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, or
`CMakeLists.txt`.
