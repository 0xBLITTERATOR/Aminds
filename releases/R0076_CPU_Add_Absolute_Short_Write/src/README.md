# R0076 — Source Contribution

R0076 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_ADD_L_DN_AW_MASK`/`MATCH`, one new private handler
  (`handle_add_l_dn_aw`, a read-modify-write plus extension-word fetch
  with no base register, reusing `am_memory_read16`/`read32`/`write32`
  and R0010's own CCR formula, all unchanged), and one new row in the
  existing opcode dispatch table (now one hundred and sixty entries).
  No new Memory primitive is introduced. See
  `../specs/add_dn_aw_semantics.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/
`src/machine/am_memory.c`, and `tests/machine/test_cpu_move.c` are
**not** modified by this Release.

With this Release, ADD's own Absolute Short mechanism is established
at `.L` size, both directions — the SIXTH ADD addressing-mode
mechanism to reach that state. No byte/word forms yet, and no
Raspberry Pi-specific code is introduced.
