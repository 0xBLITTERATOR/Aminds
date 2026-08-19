# Src — R0154

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_AND_B_PD_DN_MASK`/`MATCH`
  and `AM_CPU_OPCODE_AND_W_PD_DN_MASK`/`MATCH` constants and doc
  comment.
- `src/machine/am_cpu.c` — `handle_and_b_pd_dn` and `handle_and_w_pd_dn`
  (two new private handlers, combining ADD's own R0068 Predecrement
  byte/word decrement-then-read shape, including the A7 stack-
  alignment exception, with AND's own forward-role, fixed-V/C-clear,
  X-untouched CCR shape); two new `k_opcode_table` rows; entry-count
  comment updated to "two hundred and eighty entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
