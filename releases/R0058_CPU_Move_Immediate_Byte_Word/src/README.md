# R0058 — Source Contribution

R0058 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_B_IMM_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_IMM_DN_MASK`/`MATCH`, two new private handlers
  (`handle_move_b_imm_dn`, `handle_move_w_imm_dn`). The byte handler
  reuses `am_memory_read16` (R0004) — NOT `am_memory_read8` — masking
  the result to its own low byte, matching Musashi's own
  `m68ki_read_imm_8`; the word handler reuses `am_memory_read16`
  directly. Two new rows in the existing opcode dispatch table. No new
  Memory primitive is introduced. See
  `../specs/move_imm_dn_semantics_bw.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h`/
`src/machine/am_memory.c` are **not** modified by this Release.

No write direction (permanently out of scope for this entire
mechanism), no JMP/JSR, and no Raspberry Pi-specific code is
introduced. With this Release, MOVE's own addressing-mode surface is
100% COMPLETE — all ten mechanisms, at every size each supports, for
the first time in the milestone's history.
