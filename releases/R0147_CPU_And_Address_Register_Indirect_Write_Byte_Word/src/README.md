# Src — R0147

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_AND_B_DN_AI_MASK`/`MATCH`
  and `AM_CPU_OPCODE_AND_W_DN_AI_MASK`/`MATCH` constants and doc
  comment.
- `src/machine/am_cpu.c` — `handle_and_b_dn_ai`, `handle_and_w_dn_ai`
  (two new private handlers, narrowing R0145's own read-modify-write
  Address Register Indirect shape to byte/word, combined with AND's
  own forward-role, fixed-V/C-clear, X-untouched CCR shape at each
  width); two new `k_opcode_table` rows; entry-count comment updated
  to "two hundred and seventy entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
