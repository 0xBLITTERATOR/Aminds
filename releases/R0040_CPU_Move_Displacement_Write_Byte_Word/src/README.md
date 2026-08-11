# R0040 — Source Contribution

R0040 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_B_DN_DI_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_DN_DI_MASK`/`MATCH`, two new private handlers
  (`handle_move_b_dn_di`, `handle_move_w_dn_di`, both reusing R0038's
  own extension-word/sign-extension mechanism and `am_memory_write8`/
  `write16` unchanged), and two new rows in the existing opcode
  dispatch table. No new Memory primitive and no new helper is
  introduced by this Release. See
  `../specs/move_dn_di_semantics_bw.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h`/
`src/machine/am_memory.c` are **not** modified by this Release.

No Indexed/absolute/PC-relative/immediate addressing modes, no
JMP/JSR, and no Raspberry Pi-specific code is introduced — see the
Release Document, Section 4 ("Excluded").
