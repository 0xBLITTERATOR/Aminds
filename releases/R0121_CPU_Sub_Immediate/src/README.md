# Src — R0121

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_SUB_L_IMM_DN_MASK`/
  `MATCH` constants and doc comment; "currently decoded" instruction
  list extended; entry-count comment updated to "two hundred and
  thirty-two entries".
- `src/machine/am_cpu.c` — `handle_sub_l_imm_dn` (one new private
  handler, reading a 32-bit immediate value directly via
  `am_memory_read32` at `pc+2` — no effective-address computation at
  all); one new `k_opcode_table` row.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, or
`CMakeLists.txt`.
