# R0008 — Source Contribution

R0008 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_L_DN_DN_MASK`/`MATCH` and one new private handler
  (`handle_move_l_dn_dn`), and one new row in the existing opcode
  dispatch table. See `../specs/move_semantics.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release —
MOVE.L Dn,Dn touches no memory and introduces no new failure mode.

No MOVE.B/W, no memory-addressing form, no MOVEA, and no Raspberry
Pi-specific code is introduced — see the Release Document, Section 4
("Excluded").
