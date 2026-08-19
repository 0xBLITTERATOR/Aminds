# Src — R0166

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_AND_B_AW_DN_MASK`/`MATCH`
  and `AM_CPU_OPCODE_AND_W_AW_DN_MASK`/`MATCH` constants and doc
  comment.
- `src/machine/am_cpu.c` — `handle_and_b_aw_dn` and
  `handle_and_w_aw_dn` (two new private handlers, combining R0146's
  own narrow-read two-sided partial-width idiom with R0164's own
  no-base-register address computation); two new `k_opcode_table`
  rows; entry-count comment updated to "two hundred and ninety-eight
  entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
