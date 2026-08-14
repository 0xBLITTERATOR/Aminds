# R0083 — Source Contribution

R0083 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_ADD_L_PCIX_DN_MASK`/`MATCH`, one new private handler
  (`handle_add_l_pcix_dn`, combining R0072's own index-decode
  machinery unchanged with R0081's own program-counter-as-base
  machinery, reusing `am_memory_read16`/`read32`,
  `read_address_register` for the index role only, and R0010's own CCR
  formula, all unchanged), and one new row in the existing opcode
  dispatch table (now one hundred and seventy-four entries). No new
  Memory primitive is introduced. See
  `../specs/add_pcix_dn_semantics.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/
`src/machine/am_memory.c`, and `tests/machine/test_cpu_move.c` are
**not** modified by this Release.

With this Release, ADD's own PC-Relative Indexed mechanism is
established at `.L` size, read direction — the ONLY direction this
mechanism will ever have, by real hardware construction. No Raspberry
Pi-specific code is introduced.
