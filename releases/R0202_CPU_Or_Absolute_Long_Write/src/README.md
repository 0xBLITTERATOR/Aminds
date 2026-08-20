# Src — R0202

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_OR_L_DN_AL_MASK`/`MATCH`
  constants and doc comment.
- `src/machine/am_cpu.c` — `handle_or_l_dn_al` (one new private
  handler, combining R0198's own extension-word-first read-modify-
  write ordering with R0201's own single-32-bit-read, no-sign-
  extension address computation); one new `k_opcode_table` row;
  entry-count comment updated to "three hundred and fifty-one
  entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
