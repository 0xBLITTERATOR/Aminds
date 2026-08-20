# Src — R0210

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_OR_B_IMM_DN_MASK`/`MATCH`
  and `AM_CPU_OPCODE_OR_W_IMM_DN_MASK`/`MATCH` constants and doc
  comment.
- `src/machine/am_cpu.c` — `handle_or_b_imm_dn` and `handle_or_w_imm_dn`
  (two new private handlers, reusing `am_memory_read16` for both sizes,
  masked for byte, no `read_address_register` call at all); two new
  `k_opcode_table` rows; entry-count comment updated to "three hundred
  and sixty-four entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
