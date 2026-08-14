# Src — R0120

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_SUB_B_PCIX_DN_MASK`/
  `MATCH` and `AM_CPU_OPCODE_SUB_W_PCIX_DN_MASK`/`MATCH` constants and
  doc comment; "currently decoded" instruction list extended;
  entry-count comment updated to "two hundred and thirty-one
  entries".
- `src/machine/am_cpu.c` — `handle_sub_b_pcix_dn`,
  `handle_sub_w_pcix_dn` (two new private handlers, each combining
  R0105's own index-decode machinery with R0119's own `cpu->pc + 2`
  base machinery, narrowed to byte/word width); two new
  `k_opcode_table` rows.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, or
`CMakeLists.txt`.
