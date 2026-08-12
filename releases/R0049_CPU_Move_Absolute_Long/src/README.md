# R0049 — Source Contribution

R0049 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_L_AL_DN_MASK`/`MATCH` and one new private
  handler (`handle_move_l_al_dn`, reusing `am_memory_read32`
  (R0004) unchanged), and one new row in the existing opcode
  dispatch table. No new Memory primitive and no new address-register
  helper is introduced by this Release — like R0045's own Absolute
  Short read, this handler makes no call to `read_address_register`
  at all. See `../specs/move_al_dn_semantics.md` and
  `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h`/
`src/machine/am_memory.c` are **not** modified by this Release.

No write direction, no byte/word waves, no PC-relative/immediate
addressing modes, no JMP/JSR, and no Raspberry Pi-specific code is
introduced — see the Release Document, Section 4 ("Excluded").
