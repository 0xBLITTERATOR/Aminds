# R0066 — Source Contribution

R0066 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_ADD_L_PD_DN_MASK`/`MATCH`, one new private handler
  (`handle_add_l_pd_dn`, reusing `read_address_register`,
  `write_address_register`, `am_memory_read32`, and R0010's own CCR
  formula, all unchanged), and one new row in the existing opcode
  dispatch table (now one hundred and forty-one entries). No new
  Memory primitive and no new address-register helper is introduced.
  See `../specs/add_pd_dn_semantics.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/
`src/machine/am_memory.c`, and `tests/machine/test_cpu_move.c` are
**not** modified by this Release.

With this Release, ADD's own Predecrement mechanism is established at
`.L` size, read direction only. No byte/word forms yet, no write
direction yet, and no Raspberry Pi-specific code is introduced.
