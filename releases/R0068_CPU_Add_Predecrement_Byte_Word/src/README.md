# R0068 — Source Contribution

R0068 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_ADD_B_PD_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_W_PD_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_B_DN_PD_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_W_DN_PD_MASK`/`MATCH`, four new private handlers
  (`handle_add_b_pd_dn`, `handle_add_w_pd_dn`, `handle_add_b_dn_pd`,
  `handle_add_w_dn_pd`, reusing `read_address_register`,
  `write_address_register`, `predecrement_byte_amount`,
  `am_memory_read8`/`read16`/`write8`/`write16`, and R0013's own
  byte/word CCR formula, all unchanged), and four new rows in the
  existing opcode dispatch table (now one hundred and forty-six
  entries). No new Memory primitive, no new address-register helper,
  and no new predecrement-amount helper is introduced. See
  `../specs/add_pd_dn_semantics_bw.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/
`src/machine/am_memory.c`, and `tests/machine/test_cpu_move.c` are
**not** modified by this Release.

With this Release, ADD's own Predecrement matrix is fully complete at
all three sizes, both directions. No other addressing mode for ADD
yet, and no Raspberry Pi-specific code is introduced.
