# Src — R0132

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_CMP_L_IX_DN_MASK`/`MATCH`
  constants and doc comment; entry-count comment updated to "two
  hundred and forty-seven entries".
- `src/machine/am_cpu.c` — `handle_cmp_l_ix_dn` (one new private
  handler, combining MOVE's own R0041/SUB's own R0105 Indexed
  address-computation shape with CMP's own compute-but-never-store,
  X-never-touched CCR shape); one new `k_opcode_table` row.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
