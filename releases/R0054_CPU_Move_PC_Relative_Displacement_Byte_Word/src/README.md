# R0054 — Source Contribution

R0054 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_B_PCDI_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_PCDI_DN_MASK`/`MATCH`, two new private
  handlers (`handle_move_b_pcdi_dn`, `handle_move_w_pcdi_dn`, reusing
  `am_memory_read8`/`read16` (R0004/R0027) unchanged), and two new
  rows in the existing opcode dispatch table. No new Memory primitive
  and no new address-register helper is introduced by this Release —
  like R0053's own `.L` read, neither handler makes any call to
  `read_address_register` at all. See
  `../specs/move_pcdi_dn_semantics_bw.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h`/
`src/machine/am_memory.c` are **not** modified by this Release.

No write direction (permanently out of scope for this entire
mechanism), no PC-relative Indexed or Immediate addressing modes, no
JMP/JSR, and no Raspberry Pi-specific code is introduced. With this
Release, PC-relative Displacement addressing's own entire addressing-
mode coverage is complete.
