# Src — R0118

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_SUB_B_PCDI_DN_MASK`/
  `MATCH` and `AM_CPU_OPCODE_SUB_W_PCDI_DN_MASK`/`MATCH` constants and
  doc comment; "currently decoded" instruction list extended;
  entry-count comment updated to "two hundred and twenty-eight
  entries".
- `src/machine/am_cpu.c` — `handle_sub_b_pcdi_dn`,
  `handle_sub_w_pcdi_dn` (two new private handlers, each using
  `cpu->pc + 2` as the address-computation base instead of
  `read_address_register`); two new `k_opcode_table` rows.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, or
`CMakeLists.txt`.
