# R0044 — Source Contribution

R0044 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_B_DN_IX_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_DN_IX_MASK`/`MATCH`, two new private handlers
  (`handle_move_b_dn_ix`, `handle_move_w_dn_ix`, both reusing R0042's
  own extension-word/three-term-sum mechanism and `am_memory_write8`/
  `write16` unchanged), and two new rows in the existing opcode
  dispatch table. No new Memory primitive and no new helper is
  introduced by this Release. See
  `../specs/move_dn_ix_semantics_bw.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h`/
`src/machine/am_memory.c` are **not** modified by this Release.

No absolute/PC-relative/immediate addressing modes, no JMP/JSR, and no
Raspberry Pi-specific code is introduced — see the Release Document,
Section 4 ("Excluded").
