# Src — R0159

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_AND_B_DN_DI_MASK`/`MATCH`
  and `AM_CPU_OPCODE_AND_W_DN_DI_MASK`/`MATCH` constants and doc
  comment.
- `src/machine/am_cpu.c` — `handle_and_b_dn_di` and `handle_and_w_dn_di`
  (two new private handlers, combining ADD's own R0071 Displacement
  byte/word write-direction extension-word-first read-modify-write
  shape with AND's own forward-role, fixed-V/C-clear, X-untouched CCR
  shape); two new `k_opcode_table` rows; entry-count comment updated
  to "two hundred and eighty-eight entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
