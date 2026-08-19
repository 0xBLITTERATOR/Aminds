# Src — R0185

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_OR_L_PD_DN_MASK`/`MATCH`
  constants and doc comment.
- `src/machine/am_cpu.c` — `handle_or_l_pd_dn` (one new private
  handler, combining AND's own Predecrement decrement-then-read shape
  with OR's own forward-role, fixed-V/C-clear, X-untouched CCR shape);
  one new `k_opcode_table` row; entry-count comment updated to "three
  hundred and twenty-six entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
