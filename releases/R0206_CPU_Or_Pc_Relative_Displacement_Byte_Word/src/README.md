# Src — R0206

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_OR_B_PCDI_DN_MASK`/`MATCH`
  and `AM_CPU_OPCODE_OR_W_PCDI_DN_MASK`/`MATCH` constants and doc
  comment.
- `src/machine/am_cpu.c` — `handle_or_b_pcdi_dn` and
  `handle_or_w_pcdi_dn` (two new private handlers, narrowing R0205's
  own `.L` PC-relative Displacement shape combined with R0179's own
  two-sided partial-width OR idiom); two new `k_opcode_table` rows;
  entry-count comment updated to "three hundred and fifty-eight
  entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
