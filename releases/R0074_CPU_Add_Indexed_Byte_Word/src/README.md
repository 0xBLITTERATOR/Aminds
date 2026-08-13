# R0074 — Source Contribution

R0074 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_ADD_B_IX_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_W_IX_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_B_DN_IX_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_W_DN_IX_MASK`/`MATCH`, four new private handlers
  (`handle_add_b_ix_dn`, `handle_add_w_ix_dn`, `handle_add_b_dn_ix`,
  `handle_add_w_dn_ix`, reusing `read_address_register`,
  `am_memory_read8`/`read16`/`write8`/`write16`, and R0013's own
  byte/word CCR formula, all unchanged), and four new rows in the
  existing opcode dispatch table (now one hundred and fifty-eight
  entries). No new Memory primitive and no new address-register helper
  is introduced. See `../specs/add_ix_dn_semantics_bw.md` and
  `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/
`src/machine/am_memory.c`, and `tests/machine/test_cpu_move.c` are
**not** modified by this Release.

With this Release, ADD's own Indexed matrix is fully complete at all
three sizes, both directions — the fifth of ADD's own ten total
addressing-mode mechanisms to reach that state. No Raspberry
Pi-specific code is introduced.
