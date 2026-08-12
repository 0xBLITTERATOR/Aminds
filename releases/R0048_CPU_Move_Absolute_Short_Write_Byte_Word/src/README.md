# R0048 — Source Contribution

R0048 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_B_DN_AW_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_DN_AW_MASK`/`MATCH`, two new private handlers
  (`handle_move_b_dn_aw`, `handle_move_w_dn_aw`, reusing
  `am_memory_write8`/`write16` (R0004/R0028) unchanged), and two new
  rows in the existing opcode dispatch table. No new Memory primitive
  and no new address-register helper is introduced by this Release —
  like R0046's own `.L` write, neither handler makes any call to
  `read_address_register`/`write_address_register` at all. See
  `../specs/move_dn_aw_semantics_bw.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h`/
`src/machine/am_memory.c` are **not** modified by this Release.

No absolute long/PC-relative/immediate addressing modes, no JMP/JSR,
and no Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded"). With this Release, Absolute Short
addressing's own full read/write x byte/word/long matrix is complete.
