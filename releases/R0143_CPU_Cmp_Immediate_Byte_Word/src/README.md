# Src — R0143

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_CMP_B_IMM_DN_MASK`/
  `MATCH` and `AM_CPU_OPCODE_CMP_W_IMM_DN_MASK`/`MATCH` constants and
  doc comment; entry-count comment updated to "two hundred and
  sixty-four entries".
- `src/machine/am_cpu.c` — `handle_cmp_b_imm_dn`, `handle_cmp_w_imm_dn`
  (two new private handlers, narrowing R0142's own single-fallible-read
  Immediate shape to byte/word reads, combined with CMP's own
  compute-but-never-store, X-never-touched CCR shape at each width);
  two new `k_opcode_table` rows.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
