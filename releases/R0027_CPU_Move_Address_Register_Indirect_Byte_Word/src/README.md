# R0027 — Source Contribution

R0027 extends two existing modules at the repository root:

- `include/aminds/am_memory.h` / `src/machine/am_memory.c` — adds
  `am_memory_read8`/`am_memory_write8`, the project's first byte-
  granular Memory primitive, mirroring `am_memory_read16`/`write16`'s
  own shape (bounds-check style, signature convention) narrowed to a
  single byte. See `../docs/README.md` for why this doesn't require a
  new ADR.
- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_B_AI_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_AI_DN_MASK`/`MATCH`, two new private handlers
  (`handle_move_b_ai_dn`, `handle_move_w_ai_dn`, both reusing
  `read_address_register` (R0025) unchanged), and two new rows in the
  existing opcode dispatch table. See
  `../specs/move_ai_dn_semantics_bw.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`, and
`include/aminds/am_status.h` are **not** modified by this Release.

No MOVE.B/W Dn,(An) (write side), no MOVE.L/B/W (An),(An) (memory-to-
memory), no MOVE.B/W An,Dn, no postincrement/predecrement/
displacement/indexed/absolute/PC-relative addressing modes, no
JMP/JSR, and no Raspberry Pi-specific code is introduced — see the
Release Document, Section 4 ("Excluded").
