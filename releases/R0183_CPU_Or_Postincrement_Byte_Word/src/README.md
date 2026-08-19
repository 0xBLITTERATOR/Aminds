# Src — R0183

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_OR_B_PI_DN_MASK`/`MATCH`
  and `AM_CPU_OPCODE_OR_W_PI_DN_MASK`/`MATCH` constants and doc
  comment.
- `src/machine/am_cpu.c` — `handle_or_b_pi_dn` and `handle_or_w_pi_dn`
  (two new private handlers, combining AND's own R0150 Postincrement
  byte/word read-then-increment shape, including the A7 stack-
  alignment exception, with OR's own forward-role, fixed-V/C-clear,
  X-untouched CCR shape); two new `k_opcode_table` rows; entry-count
  comment updated to "three hundred and twenty-three entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
