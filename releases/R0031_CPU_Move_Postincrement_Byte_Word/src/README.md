# R0031 — Source Contribution

R0031 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_B_PI_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_PI_DN_MASK`/`MATCH`, one new private shared
  helper (`postincrement_byte_amount`, implementing the real MC68000
  A7 byte-size postincrement exception), two new private handlers
  (`handle_move_b_pi_dn`, `handle_move_w_pi_dn`, both reusing
  `read_address_register` (R0025) and `write_address_register`
  (R0029) unchanged), and two new rows in the existing opcode dispatch
  table. See `../specs/move_pi_dn_semantics_bw.md` and
  `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h`/
`src/machine/am_memory.c` are **not** modified by this Release.

No MOVE.B/W Dn,(An)+ (write direction), no predecrement addressing, no
displacement/indexed/absolute/PC-relative addressing modes, no
JMP/JSR, and no Raspberry Pi-specific code is introduced — see the
Release Document, Section 4 ("Excluded").
