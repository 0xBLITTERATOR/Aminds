# Src — R0176

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_AND_B_IMM_DN_MASK`/
  `MATCH` and `AM_CPU_OPCODE_AND_W_IMM_DN_MASK`/`MATCH` constants and
  doc comment; entry-count comment updated to "three hundred and
  thirteen entries".
- `src/machine/am_cpu.c` — `handle_and_b_imm_dn` and
  `handle_and_w_imm_dn` (two new private handlers, reusing
  `am_memory_read16` for both sizes, no `read_address_register` call
  at all); two new `k_opcode_table` rows.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.

With this Release, AND's own entire addressing-mode surface is 100%
complete — all ten mechanisms, every size each supports.
