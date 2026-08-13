# R0082 — Source Contribution

R0082 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_ADD_B_PCDI_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADD_W_PCDI_DN_MASK`/`MATCH`, two new private handlers
  (`handle_add_b_pcdi_dn`, `handle_add_w_pcdi_dn`, narrowing R0081's
  own `.L`-size shape, reusing `am_memory_read8`/`read16` and R0013's
  own byte/word CCR formula, all unchanged), and two new rows in the
  existing opcode dispatch table (now one hundred and seventy-three
  entries). No new Memory primitive and no new helper is introduced.
  See `../specs/add_pcdi_dn_semantics_bw.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/
`src/machine/am_memory.c`, and `tests/machine/test_cpu_move.c` are
**not** modified by this Release.

With this Release, ADD's own PC-Relative Displacement mechanism is
complete at all three sizes, its own only direction — the EIGHTH ADD
addressing-mode mechanism to reach that state. No Raspberry
Pi-specific code is introduced.
