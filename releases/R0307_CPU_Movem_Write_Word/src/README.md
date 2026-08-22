# R0307 — Source Contribution

R0307 extends two existing modules and adds one new test file — no
new ADR:

- `include/aminds/am_cpu.h` — adds 6 opcode constant pairs
  (`AM_CPU_OPCODE_MOVEM_W_RE_AI_MASK`/`MATCH` through
  `AM_CPU_OPCODE_MOVEM_W_RE_AL_MASK`/`MATCH`), inserted immediately
  after R0306's own `MOVEM_W_ER_PCIX` block and before SBCD's own
  block, with a doc comment covering the full derivation (including
  the EXT.W bit-pattern-identity finding), the reversed-bit-order/
  decrement-before-write predecrement mechanics, and the addressing-
  register-in-its-own-list resolution.
- `src/machine/am_cpu.c` — adds 2 shared helpers
  (`movem_w_read_register`, `movem_w_re_transfer`) plus 1
  predecrement-specific helper (`movem_w_re_pd_transfer`) and 6 new
  handlers (`handle_movem_w_re_ai` through `handle_movem_w_re_al`),
  placed immediately after `handle_movem_w_er_pcix`; 6 new
  `k_opcode_table` rows; entry-count doc comment bumped
  1141 → 1147.
- `tests/machine/test_cpu_movem_write.c` — **NEW FILE**, 39 checks
  across 14 test functions.
- `CMakeLists.txt` — **one new executable** (`test_cpu_movem_write`)
  — added to `add_executable`, `target_link_libraries`, `add_test`,
  and the `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every
pre-R0307 test file are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
