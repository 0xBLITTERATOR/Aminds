# R0006 — Source Contribution

R0006 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_CLR_L_MASK`/`MATCH`, `AM_CPU_OPCODE_NOT_L_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SWAP_MASK`/`MATCH`, three new private handlers
  (`handle_clr_l`, `handle_not_l`, `handle_swap`), and three new rows
  in the existing opcode dispatch table. See `../specs/clr_semantics.md`,
  `../specs/not_semantics.md`, `../specs/swap_semantics.md` and
  `../specs/cpu_register_direct_addressing.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release — none
of the three instructions touch memory or introduce a new failure
mode.

No EXT.W/EXT.L, no `.B`/`.W` size variants, no memory-addressing form
of CLR/NOT, and no Raspberry Pi-specific code is introduced — see the
Release Document, Section 4 ("Excluded").
