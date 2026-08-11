# R0034 — Source Contribution

R0034 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_L_DN_PD_MASK`/`MATCH` and one new private
  handler (`handle_move_l_dn_pd`, reusing `read_address_register` and
  `write_address_register` (R0025/R0029) both unchanged; computing the
  new, already-decremented address into a local BEFORE the Memory
  write, then committing the address register only on success), plus
  one new row in the existing opcode dispatch table. See
  `../specs/move_dn_pd_semantics.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h`/
`src/machine/am_memory.c` are **not** modified by this Release -
`MOVE.L Dn,-(An)` reuses `am_memory_write32` exactly as it already
exists, no new Memory interface was needed.

No MOVE.B/W -(An),Dn / Dn,-(An) (byte/word second wave), no
displacement/indexed/absolute/PC-relative addressing modes, no
JMP/JSR, and no Raspberry Pi-specific code is introduced — see the
Release Document, Section 4 ("Excluded").
