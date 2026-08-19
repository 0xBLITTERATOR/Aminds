# Src — R0151

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_AND_B_DN_PI_MASK`/`MATCH`
  and `AM_CPU_OPCODE_AND_W_DN_PI_MASK`/`MATCH` constants and doc
  comment.
- `src/machine/am_cpu.c` — `handle_and_b_dn_pi` and `handle_and_w_dn_pi`
  (two new private handlers, combining ADD's own R0065 Postincrement
  byte/word write-direction read-modify-write-then-increment shape,
  including the A7 stack-alignment exception, with AND's own
  forward-role, fixed-V/C-clear, X-untouched CCR shape); two new
  `k_opcode_table` rows; entry-count comment updated to "two hundred
  and seventy-six entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
