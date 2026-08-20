# Src — R0208

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_OR_B_PCIX_DN_MASK`/`MATCH`
  and `AM_CPU_OPCODE_OR_W_PCIX_DN_MASK`/`MATCH` constants and doc
  comment.
- `src/machine/am_cpu.c` — `handle_or_b_pcix_dn` and
  `handle_or_w_pcix_dn` (two new private handlers, narrowing R0207's
  own `.L` base/index formula combined with R0179's own two-sided
  partial-width OR idiom); two new `k_opcode_table` rows; entry-count
  comment updated to "three hundred and sixty-one entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
