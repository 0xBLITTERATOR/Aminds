# Src — R0214

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_EOR_B_DN_PI_MASK`/`MATCH`
  and `AM_CPU_OPCODE_EOR_W_DN_PI_MASK`/`MATCH` constants and doc
  comment.
- `src/machine/am_cpu.c` — `handle_eor_b_dn_pi`, `handle_eor_w_dn_pi`
  (two new private handlers, reusing `am_memory_read8`/`write8`,
  `am_memory_read16`/`write16`, `read_address_register`/
  `write_address_register`, and `postincrement_byte_amount` unchanged,
  combining R0213's own read-modify-write-then-increment shape with
  AND's/OR's own narrow-width write-direction idiom); two new
  `k_opcode_table` rows; entry-count comment updated to "three hundred
  and seventy entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
