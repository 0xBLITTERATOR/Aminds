# Src — R0205

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_OR_L_PCDI_DN_MASK`/
  `MATCH` constants and doc comment.
- `src/machine/am_cpu.c` — `handle_or_l_pcdi_dn` (one new private
  handler, reusing `am_memory_read16`/`read32` unchanged, no
  `read_address_register` call — the base is `cpu->pc`, not an entry in
  `cpu->a[]`); one new `k_opcode_table` row; entry-count comment
  updated to "three hundred and fifty-six entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
