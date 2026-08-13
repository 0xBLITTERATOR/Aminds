# R0057 — Source Contribution

R0057 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_L_IMM_DN_MASK`/`MATCH`, one new private handler
  (`handle_move_l_imm_dn`, reusing `am_memory_read32` (R0004) unchanged
  — the first MOVE handler with only ONE fallible Memory operation),
  and one new row in the existing opcode dispatch table. No new Memory
  primitive is introduced by this Release, and no address-register
  helper is called at all — this handler has no register operand of
  any role whatsoever. See `../specs/move_imm_dn_semantics.md` and
  `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h`/
`src/machine/am_memory.c` are **not** modified by this Release.

No write direction (permanently out of scope for this entire
mechanism, for a genuinely different reason than either PC-relative
mechanism), no byte/word forms yet, no JMP/JSR, and no Raspberry
Pi-specific code is introduced. With this Release, MOVE's own
addressing-mode coverage is complete at `.L` size for ALL TEN
mechanisms — only Immediate's own byte/word wave (R0058) remains
before MOVE's own addressing-mode surface is 100% closed.
