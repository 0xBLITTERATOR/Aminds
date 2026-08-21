# Src — R0222

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_EOR_B_DN_AW_MASK`/`MATCH`
  and `AM_CPU_OPCODE_EOR_W_DN_AW_MASK`/`MATCH` constants and doc
  comment (`MASK = 0xF1FF` at both sizes, the same shape R0221
  introduced).
- `src/machine/am_cpu.c` — `handle_eor_b_dn_aw`, `handle_eor_w_dn_aw`
  (two new private handlers, reusing `am_memory_read8`/`write8`,
  `am_memory_read16`/`write16` unchanged, with NO
  `read_address_register` call at either size, combining R0221's own
  no-base-register address computation with AND's/OR's own
  narrow-width write-direction idiom); two new `k_opcode_table` rows;
  entry-count comment updated to "three hundred and eighty-two
  entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
