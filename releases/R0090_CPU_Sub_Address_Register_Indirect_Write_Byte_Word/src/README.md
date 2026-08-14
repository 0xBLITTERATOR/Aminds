# Src — R0090

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_SUB_B_DN_AI_MASK`/
  `MATCH` and `AM_CPU_OPCODE_SUB_W_DN_AI_MASK`/`MATCH` constants and
  doc comment; "currently decoded" instruction list extended;
  entry-count comment updated to "one hundred and eighty-five
  entries".
- `src/machine/am_cpu.c` — `handle_sub_b_dn_ai` and
  `handle_sub_w_dn_ai` (two new private handlers, narrow read-modify-
  write); two new `k_opcode_table` rows.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, or `include/aminds/am_memory.h`/`.c`.
