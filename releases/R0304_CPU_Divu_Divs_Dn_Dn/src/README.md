# R0304 — Source Contribution

R0304 extends two existing modules and corrects three pre-existing
test files — no new ADR:

- `include/aminds/am_cpu.h` — adds 2 opcode constant pairs
  (`AM_CPU_OPCODE_DIVU_W_MASK`/`MATCH`, `AM_CPU_OPCODE_DIVS_W_MASK`/
  `MATCH`), inserted immediately after MULS.W's own IMM block and
  before SBCD's own block, with a doc comment covering the encoding
  derivation, the two-independent-failure-path mechanism, the CCR
  resolution on overflow, the INT32_MIN/-1 guard, and the canary-
  opcode correction record (including the discarded incorrect MOVEM
  guess).
- `src/machine/am_cpu.c` — adds 2 new file-local shared helpers
  (`divu_w_finish`, `divs_w_finish`) and 2 new handlers
  (`handle_divu_w`, `handle_divs_w`), placed immediately after
  `handle_muls_w_imm`; 2 new `k_opcode_table` rows; entry-count doc
  comment bumped 1111 → 1113.
- `tests/machine/test_cpu_divu_divs.c` — **NEW FILE**, 61 checks
  across 23 test functions, bundling both mnemonics following
  `test_cpu_mulu_muls.c`'s own precedent.
- `tests/machine/test_cpu_instruction_cycle.c` and
  `tests/machine/test_cpu_exception.c` — **CORRECTED**:
  `TEST_OPCODE_UNIMPLEMENTED` moved from DIVU.W Dy,Dx (`0x80C0`) to
  `DIVU.W (A0),D0` (`0x80D0`).
- `tests/machine/test_cpu_or.c` — **CORRECTED**: all 51 dedicated
  `test_or_*_does_not_misdecode_opmode_011_shaped_opcode` functions
  now poison `D0` to `5` before executing the opcode, asserting
  `AM_OK` plus the computed result instead of
  `AM_ERROR_OPCODE_NOT_IMPLEMENTED`.
- `CMakeLists.txt` — **one new executable** (`test_cpu_divu_divs`) —
  added to `add_executable`, `target_link_libraries`, `add_test`, and
  the `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every OTHER
pre-R0304 test file (beyond the three corrections above) are **not**
modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
