# Src — R0200

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_OR_B_DN_AW_MASK`/`MATCH`
  and `AM_CPU_OPCODE_OR_W_DN_AW_MASK`/`MATCH` constants and doc
  comment.
- `src/machine/am_cpu.c` — `handle_or_b_dn_aw` and `handle_or_w_dn_aw`
  (two new private handlers, combining R0198's own extension-word-
  first read-modify-write ordering with R0197's own no-base-register
  address computation, narrowed to byte/word width); two new
  `k_opcode_table` rows; entry-count comment updated to "three
  hundred and forty-nine entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
