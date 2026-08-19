# Src — R0180

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_OR_B_DN_AI_MASK`/`MATCH`
  and `AM_CPU_OPCODE_OR_W_DN_AI_MASK`/`MATCH` constants and doc
  comment.
- `src/machine/am_cpu.c` — `handle_or_b_dn_ai`, `handle_or_w_dn_ai`
  (two new private handlers, narrowing R0178's own read-modify-write
  Address Register Indirect shape to byte/word, combined with OR's own
  forward-role, fixed-V/C-clear, X-untouched CCR shape at each width);
  two new `k_opcode_table` rows; entry-count comment updated to "three
  hundred and nineteen entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.

With this Release, OR's own Address Register Indirect mechanism is
100% complete at every size and direction — the first of OR's own ten
mechanisms fully done.
