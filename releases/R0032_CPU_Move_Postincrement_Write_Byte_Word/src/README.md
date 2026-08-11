# R0032 — Source Contribution

R0032 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_B_DN_PI_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_DN_PI_MASK`/`MATCH`, two new private handlers
  (`handle_move_b_dn_pi`, `handle_move_w_dn_pi`, reusing
  `read_address_register` (R0025), `write_address_register` (R0029),
  and `postincrement_byte_amount` (R0031) all unchanged), and two new
  rows in the existing opcode dispatch table. See
  `../specs/move_dn_pi_semantics_bw.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h`/
`src/machine/am_memory.c` are **not** modified by this Release.

No MOVE.L/B/W (An)+,(An)+ (memory-to-memory), no predecrement
addressing, no displacement/indexed/absolute/PC-relative addressing
modes, no JMP/JSR, and no Raspberry Pi-specific code is introduced —
see the Release Document, Section 4 ("Excluded").
