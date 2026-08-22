# R0280 — Source Contribution

R0280 extends one existing module, adds one new test file, and
corrects two pre-existing test files' own canary opcodes:

- `include/aminds/am_cpu.h` — adds 1 new opcode constant pair
  (`AM_CPU_OPCODE_TRAP_MASK`/`MATCH`, `0xFFF0`/`0x4E40`, covering all
  sixteen TRAP vectors with one dispatch-table row) with a doc
  comment covering the vector derivation, the pc-advance-direction
  difference from ILLEGAL, and the canary-opcode correction rationale.
- `src/machine/am_cpu.c` — adds `handle_trap` (implemented immediately
  after `handle_rte`'s own closing brace): temporarily advances `pc`
  by 2, calls `am_cpu_raise_exception` with the vector derived from
  the opcode's own low nibble, and rolls back the pc advance if the
  call fails; 1 new `k_opcode_table` row; entry-count doc comment
  bumped 934 → 935.
- `tests/machine/test_cpu_trap.c` — **NEW FILE**, 21 tests, following
  `test_cpu_exception.c`'s own style.
- `tests/machine/test_cpu_instruction_cycle.c` (R0004) and
  `tests/machine/test_cpu_exception.c` (R0279) — canary opcode
  corrected from `TRAP #0` (`0x4E40`, now real) to `NBCD Dn`
  (`0x4800`), both re-verified passing.
- `CMakeLists.txt` — **one new executable** (`test_cpu_trap`) — added
  to `add_executable`, `target_link_libraries`, `add_test`, and the
  `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0280 test file are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").

This Release is the second to extend R0279's own `am_cpu_raise_
exception` primitive, per ADR-0009's own Future Implications section.
