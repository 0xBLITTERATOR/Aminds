# R0305 — Source Contribution

R0305 extends two existing modules and corrects two pre-existing test
files — no new ADR:

- `include/aminds/am_cpu.h` — adds 20 opcode constant pairs
  (`AM_CPU_OPCODE_DIVU_W_AI_MASK`/`MATCH` through
  `AM_CPU_OPCODE_DIVS_W_IMM_MASK`/`MATCH`), inserted immediately
  after R0304's own `Dy,Dx` block, with a doc comment covering the
  full derivation (substitution into the `Dy,Dx` base MATCH),
  real-hardware cross-check values, and the canary-opcode migration
  to DIVU's own permanently-excluded An-direct slot.
- `src/machine/am_cpu.c` — adds 20 new handlers
  (`handle_divu_w_ai` through `handle_divs_w_imm`), placed
  immediately after `handle_divs_w`, reusing R0304's own
  `divu_w_finish`/`divs_w_finish` shared helpers unchanged; 20 new
  `k_opcode_table` rows; entry-count doc comment bumped
  1113 → 1133.
- `tests/machine/test_cpu_divu_divs.c` — **extended in place** (not
  forked), 60 new checks across 21 new test functions.
- `tests/machine/test_cpu_instruction_cycle.c` and
  `tests/machine/test_cpu_exception.c` — **CORRECTED**:
  `TEST_OPCODE_UNIMPLEMENTED` moved from DIVU.W (A0),D0 (`0x80D0`) to
  DIVU's own permanently-excluded An-direct slot (`0x80C8`).
- `CMakeLists.txt` — **no new executable** (`test_cpu_divu_divs`
  extended, not forked) — only the `verify` target's own
  `COMMENT`/echo wording updated.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0305 test file are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
