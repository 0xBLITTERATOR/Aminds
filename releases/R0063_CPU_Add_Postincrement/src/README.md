# R0063 — Source Contribution

R0063 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_ADD_L_PI_DN_MASK`/`MATCH`, one new private handler
  (`handle_add_l_pi_dn`, reusing `read_address_register` and
  `write_address_register` (R0025/R0029) unchanged, combined with
  R0010's own ADD.L CCR formula unchanged), and one new row in the
  existing opcode dispatch table. No new Memory primitive and no new
  address-register helper is introduced. See
  `../specs/add_pi_dn_semantics.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/
`src/machine/am_memory.c`, and `tests/machine/test_cpu_move.c` are
**not** modified by this Release.

No write direction yet, no byte/word forms yet, and no Raspberry
Pi-specific code is introduced.
