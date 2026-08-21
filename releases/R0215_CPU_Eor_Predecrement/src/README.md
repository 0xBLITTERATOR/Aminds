# Src — R0215

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_EOR_L_DN_PD_MASK`/`MATCH`
  constants and doc comment.
- `src/machine/am_cpu.c` — `handle_eor_l_dn_pd` (one new private
  handler, reusing `am_memory_read32`/`write32`/
  `read_address_register`/`write_address_register` unchanged,
  combining R0211's own read-modify-write-at-`<ea>` shape with AND's/
  OR's own decrement-before-access ordering); one new
  `k_opcode_table` row; entry-count comment updated to "three hundred
  and seventy-one entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
