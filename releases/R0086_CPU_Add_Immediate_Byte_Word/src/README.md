# Src — R0086

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_ADD_B_IMM_DN_MASK`/
  `MATCH` and `AM_CPU_OPCODE_ADD_W_IMM_DN_MASK`/`MATCH` constants and
  doc comment; "currently decoded" instruction list extended;
  entry-count comment updated to "one hundred and seventy-nine
  entries".
- `src/machine/am_cpu.c` — `handle_add_b_imm_dn` and
  `handle_add_w_imm_dn` (two new private handlers); two new
  `k_opcode_table` rows.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, or `include/aminds/am_memory.h`/`.c`.
