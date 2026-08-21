# Src — R0217

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_EOR_L_DN_DI_MASK`/`MATCH`
  constants and doc comment.
- `src/machine/am_cpu.c` — `handle_eor_l_dn_di` (one new private
  handler, reusing `am_memory_read16`/`read32`/`write32`/
  `read_address_register` unchanged, combining the extension-word-
  first three-operation shape with EOR's own reversed-role read-
  modify-write); one new `k_opcode_table` row; entry-count comment
  updated to "three hundred and seventy-four entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
