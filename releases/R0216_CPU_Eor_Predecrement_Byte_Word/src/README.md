# Src — R0216

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_EOR_B_DN_PD_MASK`/`MATCH`
  and `AM_CPU_OPCODE_EOR_W_DN_PD_MASK`/`MATCH` constants and doc
  comment.
- `src/machine/am_cpu.c` — `handle_eor_b_dn_pd`, `handle_eor_w_dn_pd`
  (two new private handlers, reusing `am_memory_read8`/`write8`,
  `am_memory_read16`/`write16`, `read_address_register`/
  `write_address_register`, and `predecrement_byte_amount` unchanged,
  combining R0215's own decrement-then-read-modify-write shape with
  AND's/OR's own narrow-width write-direction idiom); two new
  `k_opcode_table` rows; entry-count comment updated to "three hundred
  and seventy-three entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
