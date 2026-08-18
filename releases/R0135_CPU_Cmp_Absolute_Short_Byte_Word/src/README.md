# Src — R0135

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_CMP_B_AW_DN_MASK`/`MATCH`
  and `AM_CPU_OPCODE_CMP_W_AW_DN_MASK`/`MATCH` constants and doc
  comment; entry-count comment updated to "two hundred and fifty-two
  entries".
- `src/machine/am_cpu.c` — `handle_cmp_b_aw_dn`, `handle_cmp_w_aw_dn`
  (two new private handlers, narrowing R0134's own Absolute Short
  address-computation shape to byte/word reads, combined with CMP's
  own compute-but-never-store, X-never-touched CCR shape at each
  width); two new `k_opcode_table` rows.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
