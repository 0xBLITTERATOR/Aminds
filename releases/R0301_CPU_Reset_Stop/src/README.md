# R0301 — Source Contribution

R0301 extends two existing modules, corrects two pre-existing test
files, and adds one new test file — no new ADR:

- `include/aminds/am_cpu.h` — adds 2 opcode constant pairs
  (`AM_CPU_OPCODE_RESET_MASK`/`MATCH`, `AM_CPU_OPCODE_STOP_MASK`/
  `MATCH`), inserted immediately after RTE's own block and before
  RTR's own block, with a doc comment covering the encoding, the
  disclosed scope boundary for each mnemonic, and the canary-opcode
  correction record.
- `src/machine/am_cpu.c` — adds 2 new handlers (`handle_reset`,
  `handle_stop`), placed immediately after `handle_rte`; 2 new
  `k_opcode_table` rows; entry-count doc comment bumped 1087 → 1089.
- `tests/machine/test_cpu_reset_stop.c` — **NEW FILE**, 20 checks
  across 7 test functions, bundling both mnemonics following
  `test_cpu_bsr_rts.c`'s own precedent.
- `tests/machine/test_cpu_instruction_cycle.c` — **CORRECTED**:
  `TEST_OPCODE_UNIMPLEMENTED` moved from STOP (`0x4E72`) to DIVU.W
  Dy,Dx (`0x80C0`); one stray message string also updated to match.
- `tests/machine/test_cpu_exception.c` — **CORRECTED**: the literal
  canary opcode in `test_illegal_does_not_misdecode_unimplemented_
  opcode` moved from `0x4E72` to `0x80C0`, with its own surrounding
  comments and assertion messages updated to match.
- `CMakeLists.txt` — **one new executable** (`test_cpu_reset_stop`) —
  added to `add_executable`, `target_link_libraries`, `add_test`, and
  the `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every OTHER
pre-R0301 test file (beyond the two canary-opcode corrections above)
are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
