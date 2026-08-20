# Src — R0209

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_OR_L_IMM_DN_MASK`/`MATCH`
  constants and doc comment.
- `src/machine/am_cpu.c` — `handle_or_l_imm_dn` (one new private
  handler, a single `am_memory_read32` call, no effective-address
  computation, no `read_address_register` call at all); one new
  `k_opcode_table` row; entry-count comment updated to "three hundred
  and sixty-two entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
