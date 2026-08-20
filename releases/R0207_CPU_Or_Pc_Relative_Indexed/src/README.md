# Src — R0207

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_OR_L_PCIX_DN_MASK`/
  `MATCH` constants and doc comment.
- `src/machine/am_cpu.c` — `handle_or_l_pcix_dn` (one new private
  handler, combining R0193's own index-decode machinery unchanged with
  R0205's own program-counter-as-base machinery, reusing
  `am_memory_read16`/`read32`, `read_address_register` for the index
  role only); one new `k_opcode_table` row; entry-count comment updated
  to "three hundred and fifty-nine entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
