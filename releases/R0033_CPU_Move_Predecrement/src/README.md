# R0033 — Source Contribution

R0033 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_L_PD_DN_MASK`/`MATCH` and one new private
  handler (`handle_move_l_pd_dn`, reusing `read_address_register` and
  `write_address_register` (R0025/R0029) both unchanged; computing the
  new, already-decremented address into a local BEFORE the Memory
  read, then committing both the destination register and the address
  register together only on success), plus one new row in the
  existing opcode dispatch table. See
  `../specs/move_pd_dn_semantics.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h`/
`src/machine/am_memory.c` are **not** modified by this Release -
`MOVE.L -(An),Dn` reuses `am_memory_read32` exactly as it already
exists, no new Memory interface was needed.

No MOVE.B/W -(An),Dn (byte/word second wave), no MOVE.L Dn,-(An)
(write direction), no displacement/indexed/absolute/PC-relative
addressing modes, no JMP/JSR, and no Raspberry Pi-specific code is
introduced — see the Release Document, Section 4 ("Excluded").
