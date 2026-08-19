# Src — R0178

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_OR_L_DN_AI_MASK`/`MATCH`
  constants and doc comment.
- `src/machine/am_cpu.c` — `handle_or_l_dn_ai` (one new private
  handler, combining ADD's own R0060/SUB's own R0088/AND's own R0145
  read-modify-write Address Register Indirect shape with OR's own
  forward-role, fixed-V/C-clear, X-untouched CCR shape); one new
  `k_opcode_table` row; entry-count comment updated to "three hundred
  and fifteen entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
