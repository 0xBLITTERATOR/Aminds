# Src — R0212

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_EOR_B_DN_AI_MASK`/`MATCH`
  and `AM_CPU_OPCODE_EOR_W_DN_AI_MASK`/`MATCH` constants and doc
  comment.
- `src/machine/am_cpu.c` — `handle_eor_b_dn_ai`, `handle_eor_w_dn_ai`
  (two new private handlers, reusing `am_memory_read8`/`write8`,
  `am_memory_read16`/`write16`, and `read_address_register` unchanged,
  combining R0211's own read-modify-write-at-`<ea>` shape with AND's/
  OR's own narrow-width partial-write idiom); two new
  `k_opcode_table` rows; entry-count comment updated to "three hundred
  and sixty-seven entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
