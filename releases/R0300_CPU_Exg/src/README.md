# R0300 — Source Contribution

R0300 extends two existing modules and adds one new test file — no
new ADR:

- `include/aminds/am_cpu.h` — adds 3 opcode constant pairs
  (`AM_CPU_OPCODE_EXG_DD_MASK`/`MATCH`, `_AA_`, `_DA_`), inserted
  immediately after ABCD's own block and before SBCD's own block,
  with a doc comment covering the encoding derivation and the
  AND-opmode non-collision reasoning.
- `src/machine/am_cpu.c` — adds 3 new handlers (`handle_exg_dd`,
  `handle_exg_aa`, `handle_exg_da`), placed immediately after
  `handle_sbcd_pd` and before NBCD's own block; 3 new `k_opcode_table`
  rows; entry-count doc comment bumped 1084 → 1087.
- `tests/machine/test_cpu_exg.c` — **NEW FILE**, 24 checks across 10
  test functions, following `test_cpu_swap.c`'s own style.
- `CMakeLists.txt` — **one new executable** (`test_cpu_exg`) — added
  to `add_executable`, `target_link_libraries`, `add_test`, and the
  `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0300 test file are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
