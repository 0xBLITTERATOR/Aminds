# Src — R0122

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_SUB_B_IMM_DN_MASK`/
  `MATCH` and `AM_CPU_OPCODE_SUB_W_IMM_DN_MASK`/`MATCH` constants and
  doc comment; "currently decoded" instruction list extended;
  entry-count comment updated to "two hundred and thirty-four
  entries".
- `src/machine/am_cpu.c` — `handle_sub_b_imm_dn`, `handle_sub_w_imm_dn`
  (two new private handlers, each reading a single 16-bit extension
  word at `pc+2` as the immediate value itself, masked to the low byte
  for the byte form); two new `k_opcode_table` rows.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, or
`CMakeLists.txt`.
