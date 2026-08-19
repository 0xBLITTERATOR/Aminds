# Src — R0146

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_AND_B_AI_DN_MASK`/`MATCH`
  and `AM_CPU_OPCODE_AND_W_AI_DN_MASK`/`MATCH` constants and doc
  comment.
- `src/machine/am_cpu.c` — `handle_and_b_ai_dn`, `handle_and_w_ai_dn`
  (two new private handlers, narrowing R0144's own Address Register
  Indirect address-computation shape to byte/word reads, combined with
  AND's own forward-role, fixed-V/C-clear, X-untouched CCR shape at
  each width); two new `k_opcode_table` rows; entry-count comment
  updated to "two hundred and sixty-eight entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
