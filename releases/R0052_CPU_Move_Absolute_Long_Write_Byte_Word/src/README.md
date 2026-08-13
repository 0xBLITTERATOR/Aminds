# R0052 — Source Contribution

R0052 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_B_DN_AL_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_DN_AL_MASK`/`MATCH`, two new private handlers
  (`handle_move_b_dn_al`, `handle_move_w_dn_al`, reusing
  `am_memory_read32` (R0004/R0049) and `am_memory_write8`/`write16`
  (R0004/R0028) unchanged), and two new rows in the existing opcode
  dispatch table. No new Memory primitive and no new address-register
  helper is introduced by this Release — like R0050's own `.L` write,
  neither handler makes any call to `read_address_register`/
  `write_address_register` at all. See
  `../specs/move_dn_al_semantics_bw.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h`/
`src/machine/am_memory.c` are **not** modified by this Release.

No PC-relative/immediate addressing modes, no JMP/JSR, and no
Raspberry Pi-specific code is introduced — see the Release Document,
Section 4 ("Excluded"). With this Release, Absolute Long addressing's
own full read/write x byte/word/long matrix is complete.
