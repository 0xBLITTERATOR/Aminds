# R0036 — Source Contribution

R0036 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_B_DN_PD_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_DN_PD_MATCH`, two new private handlers
  (`handle_move_b_dn_pd`, `handle_move_w_dn_pd`, both reusing
  `read_address_register` (R0025), `write_address_register` (R0029),
  and `predecrement_byte_amount` (R0035) UNCHANGED), and two new rows
  in the existing opcode dispatch table. No new helper is introduced
  by this Release. See `../specs/move_dn_pd_semantics_bw.md` and
  `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h`/
`src/machine/am_memory.c` are **not** modified by this Release.

No displacement/indexed/absolute/PC-relative addressing modes, no
JMP/JSR, and no Raspberry Pi-specific code is introduced — see the
Release Document, Section 4 ("Excluded").
