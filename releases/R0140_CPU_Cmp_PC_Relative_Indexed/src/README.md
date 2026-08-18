# Src — R0140

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_CMP_L_PCIX_DN_MASK`/
  `MATCH` constants and doc comment; entry-count comment updated to
  "two hundred and fifty-nine entries".
- `src/machine/am_cpu.c` — `handle_cmp_l_pcix_dn` (one new private
  handler, combining R0132's own Indexed brief-extension-word
  index-decode shape with R0138's own PC-relative Displacement `pc+2`
  base and CMP's own compute-but-never-store, X-never-touched CCR
  shape); one new `k_opcode_table` row.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
