# R0060 — Source Contribution

R0060 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_ADD_L_DN_AI_MASK`/`MATCH`, one new private handler
  (`handle_add_l_dn_ai`, a genuine read-modify-write: reads the
  destination via `am_memory_read32`, adds `Dn`, writes the sum back
  via `am_memory_write32`, both unchanged since R0004), and one new
  row in the existing opcode dispatch table. No new Memory primitive
  is introduced — this Release is the first to call BOTH a read and a
  write primitive at the SAME address within one handler body. See
  `../specs/add_dn_ai_semantics.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/
`src/machine/am_memory.c`, and `tests/machine/test_cpu_move.c` are
**not** modified by this Release.

No byte/word forms yet, no other addressing mode for ADD yet, and no
Raspberry Pi-specific code is introduced.
