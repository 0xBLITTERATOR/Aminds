# R0071 — Source Contribution

R0071 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_ADD_B_DI_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_W_DI_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_B_DN_DI_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_W_DN_DI_MASK`/`MATCH`, four new private handlers
  (`handle_add_b_di_dn`, `handle_add_w_di_dn`, `handle_add_b_dn_di`,
  `handle_add_w_dn_di`, reusing `read_address_register`,
  `am_memory_read8`/`read16`/`write8`/`write16`, and R0013's own
  byte/word CCR formula, all unchanged), and four new rows in the
  existing opcode dispatch table (now one hundred and fifty-two
  entries). No new Memory primitive and no new address-register helper
  is introduced. See `../specs/add_di_dn_semantics_bw.md` and
  `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/
`src/machine/am_memory.c`, and `tests/machine/test_cpu_move.c` are
**not** modified by this Release.

With this Release, ADD's own Displacement matrix is fully complete at
all three sizes, both directions. No other addressing mode for ADD
yet, and no Raspberry Pi-specific code is introduced.
