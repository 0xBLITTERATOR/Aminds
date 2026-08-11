# R0035 — Source Contribution

R0035 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_B_PD_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_PD_DN_MASK`/`MATCH`, one new private shared
  helper (`predecrement_byte_amount`, implementing the real MC68000
  A7 byte-size predecrement exception - deliberately a fresh function,
  not a reuse of R0031's own `postincrement_byte_amount`), two new
  private handlers (`handle_move_b_pd_dn`, `handle_move_w_pd_dn`, both
  reusing `read_address_register` (R0025) and `write_address_register`
  (R0029) unchanged), and two new rows in the existing opcode dispatch
  table. See `../specs/move_pd_dn_semantics_bw.md` and
  `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h`/
`src/machine/am_memory.c` are **not** modified by this Release.

No MOVE.B/W Dn,-(An) (write direction), no displacement/indexed/
absolute/PC-relative addressing modes, no JMP/JSR, and no Raspberry
Pi-specific code is introduced — see the Release Document, Section 4
("Excluded").
