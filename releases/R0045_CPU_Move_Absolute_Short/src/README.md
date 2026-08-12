# R0045 — Source Contribution

R0045 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_L_AW_DN_MASK`/`MATCH` and one new private
  handler (`handle_move_l_aw_dn`, reusing `am_memory_read16`/`read32`
  (R0004/R0025) unchanged), and one new row in the existing opcode
  dispatch table. No new Memory primitive and no new address-register
  helper is introduced by this Release — unlike every prior
  addressing-mode mechanism, this handler makes no call to
  `read_address_register`/`write_address_register` at all, since
  Absolute Short has no register operand contributing to its own
  address computation. See `../specs/move_aw_dn_semantics.md` and
  `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h`/
`src/machine/am_memory.c` are **not** modified by this Release.

No write direction, no byte/word waves, no absolute long/PC-relative/
immediate addressing modes, no JMP/JSR, and no Raspberry Pi-specific
code is introduced — see the Release Document, Section 4 ("Excluded").
