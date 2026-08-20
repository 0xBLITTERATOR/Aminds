# Src — R0199

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_OR_B_AW_DN_MASK`/`MATCH`
  and `AM_CPU_OPCODE_OR_W_AW_DN_MASK`/`MATCH` constants and doc
  comment.
- `src/machine/am_cpu.c` — `handle_or_b_aw_dn` and `handle_or_w_aw_dn`
  (two new private handlers, combining R0179's own narrow-read
  two-sided partial-width idiom with R0197's own no-base-register
  address computation); two new `k_opcode_table` rows; entry-count
  comment updated to "three hundred and forty-seven entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
