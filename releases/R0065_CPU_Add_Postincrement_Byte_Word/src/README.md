# R0065 — Source Contribution

R0065 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_ADD_B_PI_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_W_PI_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_B_DN_PI_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_W_DN_PI_MASK`/`MATCH`, four new private handlers
  (`handle_add_b_pi_dn`, `handle_add_w_pi_dn`, `handle_add_b_dn_pi`,
  `handle_add_w_dn_pi`, reusing `read_address_register`,
  `write_address_register`, `postincrement_byte_amount`,
  `am_memory_read8`/`read16`/`write8`/`write16`, and R0013's own
  byte/word CCR formula, all unchanged), and four new rows in the
  existing opcode dispatch table (now one hundred and forty entries).
  No new Memory primitive, no new address-register helper, and no new
  postincrement-amount helper is introduced. See
  `../specs/add_pi_dn_semantics_bw.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/
`src/machine/am_memory.c`, and `tests/machine/test_cpu_move.c` are
**not** modified by this Release.

With this Release, ADD's own Postincrement matrix is fully complete at
all three sizes, both directions. No other addressing mode for ADD
yet, and no Raspberry Pi-specific code is introduced.
