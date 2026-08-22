# R0308 — Source Contribution

R0308 extends two existing modules and adds one new test file — no
new ADR:

- `include/aminds/am_cpu.h` — adds 14 opcode constant pairs
  (`AM_CPU_OPCODE_MOVEM_L_ER_AI_MASK`/`MATCH` through
  `AM_CPU_OPCODE_MOVEM_L_RE_AL_MASK`/`MATCH`), inserted immediately
  after R0307's own `MOVEM_W_RE_AL` block and before SBCD's own
  block, with a doc comment covering the `+0x40` derivation, the two
  Musashi cross-check values, and predecrement's own split-word write
  ordering.
- `src/machine/am_cpu.c` — adds 4 shared helpers
  (`movem_l_write_register`, `movem_l_er_transfer`,
  `movem_l_re_transfer`, `movem_l_re_pd_transfer`) and 14 new
  handlers (`handle_movem_l_er_ai` through `handle_movem_l_re_al`),
  placed immediately after `handle_movem_w_re_al`; 14 new
  `k_opcode_table` rows; entry-count doc comment bumped
  1147 → 1161. Reuses `movem_w_read_register` (R0307) unchanged for
  the write direction's own source read.
- `tests/machine/test_cpu_movem_long.c` — **NEW FILE**, 47 checks
  across 18 test functions.
- `CMakeLists.txt` — **one new executable** (`test_cpu_movem_long`)
  — added to `add_executable`, `target_link_libraries`, `add_test`,
  and the `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every
pre-R0308 test file are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
