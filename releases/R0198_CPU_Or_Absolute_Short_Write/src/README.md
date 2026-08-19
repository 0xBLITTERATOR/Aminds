# Src — R0198

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_OR_L_DN_AW_MASK`/`MATCH`
  constants and doc comment.
- `src/machine/am_cpu.c` — `handle_or_l_dn_aw` (one new private
  handler, combining R0190's own extension-word-first read-modify-
  write ordering with R0197's own no-base-register address
  computation); one new `k_opcode_table` row; entry-count comment
  updated to "three hundred and forty-five entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
