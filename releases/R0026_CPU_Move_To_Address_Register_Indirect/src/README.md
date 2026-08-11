# R0026 — Source Contribution

R0026 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_L_DN_AI_MASK`/`MATCH` and one new private handler
  (`handle_move_l_dn_ai`, reusing `read_address_register` (R0025)
  unchanged on the destination side, and performing `MOVE`'s own first
  handler-initiated Memory write via `am_memory_write32`), plus one new
  row in the existing opcode dispatch table. See
  `../specs/move_dn_ai_semantics.md` and `../docs/README.md` for why
  this doesn't require a new ADR despite being `MOVE`'s own first
  Memory-writing handler.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release —
`MOVE.L Dn,(An)` reuses `am_memory_write32` exactly as it already
exists, no new Memory interface was needed.

No MOVE.B/W Dn,(An), no MOVE.L (An),(An) (memory-to-memory), no
MOVE.L Dn,An, no postincrement/predecrement/displacement/indexed/
absolute/PC-relative addressing modes, no JMP/JSR, and no Raspberry
Pi-specific code is introduced — see the Release Document, Section 4
("Excluded").
