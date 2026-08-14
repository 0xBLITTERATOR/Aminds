# Src — R0089

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_SUB_B_AI_DN_MASK`/
  `MATCH` and `AM_CPU_OPCODE_SUB_W_AI_DN_MASK`/`MATCH` constants and
  doc comment; "currently decoded" instruction list extended;
  entry-count comment updated to "one hundred and eighty-three
  entries".
- `src/machine/am_cpu.c` — `handle_sub_b_ai_dn` and
  `handle_sub_w_ai_dn` (two new private handlers); two new
  `k_opcode_table` rows.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, or `include/aminds/am_memory.h`/`.c`.
