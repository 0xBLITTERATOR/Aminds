# R0309 — Source Contribution

R0309 extends two existing modules and adds one new test file — no
new ADR:

- `include/aminds/am_cpu.h` — adds 4 opcode constant pairs
  (`AM_CPU_OPCODE_MOVEP_W_ER_MASK`/`MATCH` through
  `AM_CPU_OPCODE_MOVEP_L_RE_MASK`/`MATCH`), inserted immediately
  after R0308's own `MOVEM_L_RE_AL` block and before SBCD's own
  block, with a doc comment covering the full derivation, the byte-
  interleaved transfer mechanism, and the `am_memory_write8` first-
  caller note.
- `include/aminds/am_memory.h` — corrects `am_memory_write8`'s own
  stale doc comment (which claimed no CPU handler called it since
  R0027) to name MOVEP as its first real caller.
- `src/machine/am_cpu.c` — adds 4 new handlers (`handle_movep_w_er`,
  `handle_movep_l_er`, `handle_movep_w_re`, `handle_movep_l_re`),
  placed immediately after `handle_movem_l_re_al`; 4 new
  `k_opcode_table` rows; entry-count doc comment bumped
  1161 → 1165.
- `tests/machine/test_cpu_movep.c` — **NEW FILE**, 33 checks across
  13 test functions.
- `CMakeLists.txt` — **one new executable** (`test_cpu_movep`) —
  added to `add_executable`, `target_link_libraries`, `add_test`, and
  the `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `src/machine/am_memory.c`,
`docs/adr/` (no new ADR), and every pre-R0309 test file are **not**
modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
