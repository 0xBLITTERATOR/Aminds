# R0293 — Source Contribution

R0293 extends two existing modules and adds one new test file — no
new ADR:

- `include/aminds/am_cpu.h` — adds 4 opcode constant pairs
  (`AM_CPU_OPCODE_ABCD_MASK`/`MATCH` through `AM_CPU_OPCODE_SBCD_PD_
  MASK`/`MATCH`), inserted immediately after ADDX/SUBX's own block and
  before EXT.W/EXT.L, with a doc comment covering the full encoding
  derivation, the decimal-correction algorithm, and the documented N/V
  resolution.
- `src/machine/am_cpu.c` — adds 4 new handlers, placed immediately
  after ADDX/SUBX's own handlers and before SWAP; 4 new
  `k_opcode_table` rows; entry-count doc comment bumped 1051 → 1055.
- `tests/machine/test_cpu_abcd_sbcd.c` — **NEW FILE**, 44 checks
  across 19 test functions, bundling both mnemonics following
  `test_cpu_addx_subx.c`'s own structure.
- `CMakeLists.txt` — **one new executable** (`test_cpu_abcd_sbcd`) —
  added to `add_executable`, `target_link_libraries`, `add_test`, and
  the `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0293 test file are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
