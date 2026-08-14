# Src — R0104

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_CLR_B_MASK`/`MATCH`,
  `AM_CPU_OPCODE_CLR_W_MASK`/`MATCH`, `AM_CPU_OPCODE_NOT_B_MASK`/`MATCH`,
  `AM_CPU_OPCODE_NOT_W_MASK`/`MATCH` constants and doc comment;
  "currently decoded" instruction list extended; entry-count comment
  updated to "two hundred and seven entries".
- `src/machine/am_cpu.c` — `handle_clr_b`, `handle_clr_w`,
  `handle_not_b`, `handle_not_w` (four new private handlers); four new
  `k_opcode_table` rows.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, or `include/aminds/am_memory.h`/`.c`.
