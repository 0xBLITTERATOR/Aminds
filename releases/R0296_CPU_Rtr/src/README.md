# R0296 — Source Contribution

R0296 extends two existing modules, corrects two pre-existing test
files, and adds one new test file — no new ADR:

- `include/aminds/am_cpu.h` — adds 1 opcode constant pair
  (`AM_CPU_OPCODE_RTR_MASK`/`MATCH`), inserted immediately after RTE's
  own block and before TRAP's own block, with a doc comment covering
  the encoding, the frame-shape/register-access derivation, and the
  canary-opcode correction record.
- `src/machine/am_cpu.c` — adds 1 new handler (`handle_rtr`), placed
  immediately after `handle_rts` and before the ILLEGAL/RTE doc
  comment block; 1 new `k_opcode_table` row; entry-count doc comment
  bumped 1071 → 1072.
- `tests/machine/test_cpu_rtr.c` — **NEW FILE**, 15 checks across 7
  test functions, following `test_cpu_bsr_rts.c`'s own style.
- `tests/machine/test_cpu_instruction_cycle.c` — **CORRECTED**:
  `TEST_OPCODE_UNIMPLEMENTED` moved from RTR (`0x4E77`) to TRAPV
  (`0x4E76`); one stray message string also updated to match.
- `tests/machine/test_cpu_exception.c` — **CORRECTED**: the literal
  canary opcode in `test_illegal_does_not_misdecode_unimplemented_
  opcode` moved from `0x4E77` to `0x4E76`, with its own surrounding
  comments and assertion messages updated to match.
- `CMakeLists.txt` — **one new executable** (`test_cpu_rtr`) — added
  to `add_executable`, `target_link_libraries`, `add_test`, and the
  `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every OTHER
pre-R0296 test file (beyond the two canary-opcode corrections above)
are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
