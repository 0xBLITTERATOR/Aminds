# R0080 — Source Contribution

R0080 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_ADD_B_AL_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_W_AL_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_B_DN_AL_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_W_DN_AL_MASK`/`MATCH`, four new private handlers
  (`handle_add_b_al_dn`, `handle_add_w_al_dn`, `handle_add_b_dn_al`,
  `handle_add_w_dn_al`, narrowing R0078's/R0079's own `.L`-size
  Absolute Long shape, reusing `am_memory_read32`/`read8`/`read16`/
  `write8`/`write16` and R0013's own byte/word CCR formula, all
  unchanged), and four new rows in the existing opcode dispatch table
  (now one hundred and seventy entries). No new Memory primitive and
  no new helper is introduced. See
  `../specs/add_al_dn_semantics_bw.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/
`src/machine/am_memory.c`, and `tests/machine/test_cpu_move.c` are
**not** modified by this Release.

With this Release, ADD's own Absolute Long mechanism is complete at
all three sizes, both directions — the SEVENTH ADD addressing-mode
mechanism to reach that state at every size it supports. No Raspberry
Pi-specific code is introduced.
