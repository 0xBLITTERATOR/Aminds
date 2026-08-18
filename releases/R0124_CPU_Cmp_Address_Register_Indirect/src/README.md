# Src — R0124

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_CMP_L_AI_DN_MASK`/`MATCH`
  constants and doc comment; entry-count comment updated to "two
  hundred and thirty-five entries".
- `src/machine/am_cpu.c` — `handle_cmp_l_ai_dn` (one new private
  handler, reusing SUB's own R0087 Address Register Indirect address-
  computation shape combined with CMP's own compute-but-never-store,
  X-never-touched CCR shape); one new `k_opcode_table` row.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
