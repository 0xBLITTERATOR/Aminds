# Src — R0127

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_CMP_B_PI_DN_MASK`/`MATCH`
  and `AM_CPU_OPCODE_CMP_W_PI_DN_MASK`/`MATCH` constants and doc
  comment; entry-count comment updated to "two hundred and forty
  entries".
- `src/machine/am_cpu.c` — `handle_cmp_b_pi_dn`, `handle_cmp_w_pi_dn`
  (two new private handlers, each combining SUB's own R0092 narrow-read
  Postincrement address-computation shape, including the
  `postincrement_byte_amount()` A7 exception, with CMP's own
  compute-but-never-store, X-never-touched CCR shape); two new
  `k_opcode_table` rows.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
