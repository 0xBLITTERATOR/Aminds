# Src — R0188

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_OR_B_DN_PD_MASK`/`MATCH`
  and `AM_CPU_OPCODE_OR_W_DN_PD_MASK`/`MATCH` constants and doc
  comment.
- `src/machine/am_cpu.c` — `handle_or_b_dn_pd` and `handle_or_w_dn_pd`
  (two new private handlers, combining AND's own R0155 Predecrement
  byte/word write-direction decrement-then-read-modify-write shape,
  including the A7 stack-alignment exception, with OR's own
  forward-role, fixed-V/C-clear, X-untouched CCR shape); two new
  `k_opcode_table` rows; entry-count comment updated to "three hundred
  and thirty-one entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
