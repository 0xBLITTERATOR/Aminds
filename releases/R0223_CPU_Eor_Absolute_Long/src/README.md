# Src — R0223

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_EOR_L_DN_AL_MASK`/`MATCH`
  constants and doc comment.
- `src/machine/am_cpu.c` — `handle_eor_l_dn_al` (one new private
  handler, reusing `am_memory_read32`/`write32` unchanged, with NO
  `read_address_register` call, combining the read-modify-write-at-
  `<ea>` shape established at R0211 with AND's own single-32-bit-read
  address computation); one new `k_opcode_table` row; entry-count
  comment updated to "three hundred and eighty-three entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
