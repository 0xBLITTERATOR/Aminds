# R0009 — Source Contribution

R0009 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_B_DN_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_MOVE_W_DN_DN_MASK`/`MATCH`, two new private handlers
  (`handle_move_b_dn_dn`, `handle_move_w_dn_dn`), and two new rows in
  the existing opcode dispatch table. See
  `../specs/move_semantics_bw.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release —
neither MOVE.B nor MOVE.W touches memory or introduces a new failure
mode.

No memory-addressing form, no MOVEA.B/MOVEA.W, and no Raspberry
Pi-specific code is introduced — see the Release Document, Section 4
("Excluded").
