# Src — R0085

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_ADD_L_IMM_DN_MASK`/
  `MATCH` constants and doc comment; "currently decoded" instruction
  list extended; entry-count comment updated to "one hundred and
  seventy-seven entries".
- `src/machine/am_cpu.c` — `handle_add_l_imm_dn` (one new private
  handler, single `am_memory_read32` call, no effective-address
  computation); one new `k_opcode_table` row.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, or `include/aminds/am_memory.h`/`.c`.
