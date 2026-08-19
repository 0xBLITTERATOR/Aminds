# Src — R0175

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_AND_L_IMM_DN_MASK`/
  `MATCH` constants and doc comment; entry-count comment updated to
  "three hundred and eleven entries".
- `src/machine/am_cpu.c` — `handle_and_l_imm_dn` (one new private
  handler, single `am_memory_read32` call, no effective-address
  computation, no `read_address_register` call at all); one new
  `k_opcode_table` row.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
