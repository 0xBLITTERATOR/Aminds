# Src — R0182

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_OR_L_DN_PI_MASK`/`MATCH`
  constants and doc comment.
- `src/machine/am_cpu.c` — `handle_or_l_dn_pi` (one new private
  handler, combining AND's own Postincrement write-direction
  read-modify-write-then-increment shape with OR's own forward-role,
  fixed-V/C-clear, X-untouched CCR shape); one new `k_opcode_table`
  row; entry-count comment updated to "three hundred and twenty-one
  entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
