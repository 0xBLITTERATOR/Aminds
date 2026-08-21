# Src — R0221

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_EOR_L_DN_AW_MASK`/`MATCH`
  constants and doc comment (a new `0xF1FF` MASK shape for EOR).
- `src/machine/am_cpu.c` — `handle_eor_l_dn_aw` (one new private
  handler, reusing `am_memory_read16`/`read32`/`write32` unchanged,
  with NO `read_address_register` call at all - the first EOR handler
  with zero register reads for its own address computation); one new
  `k_opcode_table` row; entry-count comment updated to "three hundred
  and eighty entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
