# Src — R0167

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_AND_B_DN_AW_MASK`/`MATCH`
  and `AM_CPU_OPCODE_AND_W_DN_AW_MASK`/`MATCH` constants and doc
  comment.
- `src/machine/am_cpu.c` — `handle_and_b_dn_aw` and
  `handle_and_w_dn_aw` (two new private handlers, combining R0165's
  own extension-word-first read-modify-write ordering with R0164's own
  no-base-register address computation, narrowed to byte/word width);
  two new `k_opcode_table` rows; entry-count comment updated to
  "three hundred entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
