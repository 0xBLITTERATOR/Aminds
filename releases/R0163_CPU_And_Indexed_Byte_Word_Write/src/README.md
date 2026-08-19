# Src — R0163

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_AND_B_DN_IX_MASK`/`MATCH`
  and `AM_CPU_OPCODE_AND_W_DN_IX_MASK`/`MATCH` constants and doc
  comment.
- `src/machine/am_cpu.c` — `handle_and_b_dn_ix` and
  `handle_and_w_dn_ix` (two new private handlers, combining R0159's
  own byte/word write-direction narrow read-modify-write idiom with
  R0160's own index-decode formula); two new `k_opcode_table` rows;
  entry-count comment updated to "two hundred and ninety-four
  entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
