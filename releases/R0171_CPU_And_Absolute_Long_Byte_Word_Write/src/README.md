# Src — R0171

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_AND_B_DN_AL_MASK`/`MATCH`
  and `AM_CPU_OPCODE_AND_W_DN_AL_MASK`/`MATCH` constants and doc
  comment.
- `src/machine/am_cpu.c` — `handle_and_b_dn_al` and
  `handle_and_w_dn_al` (two new private handlers, combining R0169's
  own extension-word-first read-modify-write ordering with R0168's own
  single-32-bit-read, no-sign-extension address computation, narrowed
  to byte/word width); two new `k_opcode_table` rows; entry-count
  comment updated to "three hundred and six entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
