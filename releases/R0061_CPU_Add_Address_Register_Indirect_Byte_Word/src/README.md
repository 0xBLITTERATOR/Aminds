# R0061 — Source Contribution

R0061 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_ADD_B_AI_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_ADD_W_AI_DN_MASK`/`MATCH`, two new private handlers
  (`handle_add_b_ai_dn`, `handle_add_w_ai_dn`, reusing
  `read_address_register`, `am_memory_read8`/`read16`, and R0013's own
  byte/word ADD CCR formula, all unchanged), and two new rows in the
  existing opcode dispatch table. No new Memory primitive is
  introduced. See `../specs/add_ai_dn_semantics_bw.md` and
  `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/
`src/machine/am_memory.c`, and `tests/machine/test_cpu_move.c` are
**not** modified by this Release.

No write direction yet, no other addressing mode for ADD yet, and no
Raspberry Pi-specific code is introduced.
