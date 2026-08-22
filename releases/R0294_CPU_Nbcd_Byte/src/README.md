# R0294 — Source Contribution

R0294 extends two existing modules, corrects two pre-existing test
files, and adds one new test file — no new ADR:

- `include/aminds/am_cpu.h` — adds 8 opcode constant pairs
  (`AM_CPU_OPCODE_NBCD_MASK`/`MATCH` through `AM_CPU_OPCODE_NBCD_AL_
  MASK`/`MATCH`), inserted immediately after ABCD/SBCD's own block and
  before EXT.W/EXT.L, with a doc comment covering the full encoding
  derivation and the canary-opcode correction record.
- `src/machine/am_cpu.c` — adds 8 new handlers, placed immediately
  after ABCD/SBCD's own handlers and before SWAP; 8 new
  `k_opcode_table` rows; entry-count doc comment bumped 1055 → 1063.
- `tests/machine/test_cpu_nbcd.c` — **NEW FILE**, 40 checks across 16
  test functions, following `test_cpu_negx.c`'s own single-operand
  structure.
- `tests/machine/test_cpu_instruction_cycle.c` — **CORRECTED**:
  `TEST_OPCODE_UNIMPLEMENTED` moved from NBCD (`0x4800`) to TAS.B Dn
  (`0x4AC0`); one stray message string also updated to match.
- `tests/machine/test_cpu_exception.c` — **CORRECTED**: the literal
  canary opcode in `test_illegal_does_not_misdecode_unimplemented_
  opcode` moved from `0x4800` to `0x4AC0`, with its own surrounding
  comments and assertion messages updated to match.
- `CMakeLists.txt` — **one new executable** (`test_cpu_nbcd`) — added
  to `add_executable`, `target_link_libraries`, `add_test`, and the
  `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every OTHER
pre-R0294 test file (beyond the two canary-opcode corrections above)
are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
