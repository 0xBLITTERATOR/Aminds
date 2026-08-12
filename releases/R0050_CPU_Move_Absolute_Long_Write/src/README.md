# R0050 — Source Contribution

R0050 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_L_DN_AL_MASK`/`MATCH` and one new private
  handler (`handle_move_l_dn_al`, reusing `am_memory_read32`/`write32`
  (R0004/R0026) unchanged), and one new row in the existing opcode
  dispatch table. No new Memory primitive and no new address-register
  helper is introduced by this Release — like R0049's own read
  direction, this handler makes no call to `read_address_register`/
  `write_address_register` at all, on either side of the instruction.
  See `../specs/move_dn_al_semantics.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h`/
`src/machine/am_memory.c` are **not** modified by this Release.

No byte/word waves (either direction), no PC-relative/immediate
addressing modes, no JMP/JSR, and no Raspberry Pi-specific code is
introduced — see the Release Document, Section 4 ("Excluded").
