# Src — R0148

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_AND_L_PI_DN_MASK`/`MATCH`
  constants and doc comment.
- `src/machine/am_cpu.c` — `handle_and_l_pi_dn` (one new private
  handler, combining ADD's own R0063/SUB's own R0091 Postincrement
  read-then-increment shape with AND's own forward-role,
  fixed-V/C-clear, X-untouched CCR shape); one new `k_opcode_table`
  row; entry-count comment updated to "two hundred and seventy-one
  entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
