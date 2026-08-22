# R0297 — Source Contribution

R0297 extends two existing modules, corrects two pre-existing test
files, and adds one new test file — no new ADR:

- `include/aminds/am_cpu.h` — adds 1 opcode constant pair
  (`AM_CPU_OPCODE_TRAPV_MASK`/`MATCH`), inserted immediately after
  TRAP's own block and before Scc's own block, with a doc comment
  covering the encoding, the semantics, and the canary-opcode
  correction record (including a fix to an inaccurate claim in R0296's
  own predecessor doc comment).
- `src/machine/am_cpu.c` — adds 1 new handler (`handle_trapv`), placed
  immediately after `handle_trap`; 1 new `k_opcode_table` row;
  entry-count doc comment bumped 1072 → 1073.
- `tests/machine/test_cpu_trapv.c` — **NEW FILE**, 13 checks across 4
  test functions, following `test_cpu_trap.c`'s own style.
- `tests/machine/test_cpu_instruction_cycle.c` — **CORRECTED**:
  `TEST_OPCODE_UNIMPLEMENTED` moved from TRAPV (`0x4E76`) to STOP
  (`0x4E72`); one stray message string also updated to match.
- `tests/machine/test_cpu_exception.c` — **CORRECTED**: the literal
  canary opcode in `test_illegal_does_not_misdecode_unimplemented_
  opcode` moved from `0x4E76` to `0x4E72`, with its own surrounding
  comments and assertion messages updated to match.
- `CMakeLists.txt` — **one new executable** (`test_cpu_trapv`) —
  added to `add_executable`, `target_link_libraries`, `add_test`, and
  the `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every OTHER
pre-R0297 test file (beyond the two canary-opcode corrections above)
are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
