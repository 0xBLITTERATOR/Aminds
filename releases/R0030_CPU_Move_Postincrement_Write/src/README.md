# R0030 — Source Contribution

R0030 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_L_DN_PI_MASK`/`MATCH` and one new private
  handler (`handle_move_l_dn_pi`, reusing `read_address_register`
  (R0025) and `write_address_register` (R0029) unchanged, and
  `am_memory_write32` unchanged - no new Memory primitive), plus one
  new row in the existing opcode dispatch table. See
  `../specs/move_dn_pi_semantics.md` and `../docs/README.md` for why
  this doesn't require a new ADR.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h`/
`src/machine/am_memory.c` are **not** modified by this Release.

No MOVE.B/W (An)+,Dn / Dn,(An)+ (byte/word second wave), no
predecrement addressing, no displacement/indexed/absolute/PC-relative
addressing modes, no JMP/JSR, and no Raspberry Pi-specific code is
introduced — see the Release Document, Section 4 ("Excluded").
