# Src — R0186

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_OR_L_DN_PD_MASK`/`MATCH`
  constants and doc comment.
- `src/machine/am_cpu.c` — `handle_or_l_dn_pd` (one new private
  handler, combining AND's own Predecrement write-direction
  decrement-then-read-modify-write shape with OR's own forward-role,
  fixed-V/C-clear, X-untouched CCR shape); one new `k_opcode_table`
  row; entry-count comment updated to "three hundred and twenty-seven
  entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
