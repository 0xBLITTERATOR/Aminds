# R0047 — Source Contribution

R0047 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_B_AW_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_AW_DN_MASK`/`MATCH`, two new private handlers
  (`handle_move_b_aw_dn`, `handle_move_w_aw_dn`, reusing
  `am_memory_read8`/`read16` (R0004/R0027) unchanged), and two new
  rows in the existing opcode dispatch table. No new Memory primitive
  and no new address-register helper is introduced by this Release —
  like R0045's own `.L` read, neither handler makes any call to
  `read_address_register` at all. See
  `../specs/move_aw_dn_semantics_bw.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h`/
`src/machine/am_memory.c` are **not** modified by this Release.

No write-direction byte/word wave, no absolute long/PC-relative/
immediate addressing modes, no JMP/JSR, and no Raspberry Pi-specific
code is introduced — see the Release Document, Section 4 ("Excluded").
