# R0302 — Source Contribution

R0302 extends two existing modules and corrects one pre-existing test
file — no new ADR:

- `include/aminds/am_cpu.h` — adds 2 opcode constant pairs
  (`AM_CPU_OPCODE_MULU_W_MASK`/`MATCH`, `AM_CPU_OPCODE_MULS_W_MASK`/
  `MATCH`), inserted immediately after EXG's own block and before
  SBCD's own block, with a doc comment covering the encoding
  derivation, the width-widening mechanism, the V/C-unconditionally-
  clear rationale, and the deliberate `Dy,Dx`-only scoping.
- `src/machine/am_cpu.c` — adds 2 new handlers (`handle_mulu_w`,
  `handle_muls_w`), placed immediately after `handle_exg_da`; 2 new
  `k_opcode_table` rows; entry-count doc comment bumped 1089 → 1091.
- `tests/machine/test_cpu_and.c` — **CORRECTED**: all 49 sites using
  `OPCODE_AND_OPMODE_011_SHAPE` (`0xC0C0`) moved from asserting
  `AM_ERROR_OPCODE_NOT_IMPLEMENTED` to asserting the real `MULU.W
  D0,D0` result, via a Python regex script matching the exact
  two-CHECK assertion block.
- `tests/machine/test_cpu_mulu_muls.c` — **NEW FILE**, 34 checks
  across 17 test functions, bundling both mnemonics following
  `test_cpu_exg.c`'s own precedent.
- `CMakeLists.txt` — **one new executable** (`test_cpu_mulu_muls`) —
  added to `add_executable`, `target_link_libraries`, `add_test`, and
  the `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every OTHER
pre-R0302 test file (beyond the one canary-opcode correction above)
are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
