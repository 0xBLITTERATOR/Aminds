# R0062 — Source Contribution

R0062 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_ADD_B_DN_AI_MASK`/`MATCH` and
  `AM_CPU_OPCODE_ADD_W_DN_AI_MASK`/`MATCH`, two new private handlers
  (`handle_add_b_dn_ai`, `handle_add_w_dn_ai`, genuine read-modify-
  writes reusing `am_memory_read8`/`write8`/`read16`/`write16`, all
  unchanged since R0028), and two new rows in the existing opcode
  dispatch table. No new Memory primitive is introduced. See
  `../specs/add_dn_ai_semantics_bw.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/
`src/machine/am_memory.c`, and `tests/machine/test_cpu_move.c` are
**not** modified by this Release.

With this Release, ADD's own plain Address Register Indirect matrix
is fully complete. No other addressing mode for ADD yet, and no
Raspberry Pi-specific code is introduced.
