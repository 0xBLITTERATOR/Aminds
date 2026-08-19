# Src — R0174

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_AND_B_PCIX_DN_MASK`/
  `MATCH` and `AM_CPU_OPCODE_AND_W_PCIX_DN_MASK`/`MATCH` constants and
  doc comment.
- `src/machine/am_cpu.c` — `handle_and_b_pcix_dn`,
  `handle_and_w_pcix_dn` (two new private handlers, narrowing R0173's
  own `.L`-size shape, reusing `am_memory_read8`/`read16`,
  `read_address_register` for the index role, and R0019's own
  byte/word CCR formula, all unchanged); two new `k_opcode_table` rows;
  entry-count comment updated to "three hundred and ten entries". No
  new Memory primitive and no new helper is introduced.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.

With this Release, AND's own PC-Relative Indexed mechanism is complete
at all three sizes, its own only direction — the ninth AND
addressing-mode mechanism to reach that state.
