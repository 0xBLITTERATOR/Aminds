# R0292 — Source Contribution

R0292 extends two existing modules and adds one new test file — no
new ADR:

- `include/aminds/am_cpu.h` — adds 12 opcode constant pairs
  (`AM_CPU_OPCODE_ADDX_B_MASK`/`MATCH` through `AM_CPU_OPCODE_SUBX_L_
  PD_MASK`/`MATCH`), inserted immediately after NEGX's own memory-form
  block and before EXT.W/EXT.L, with a doc comment covering the full
  encoding derivation, the load-bearing R/M bit-position rationale
  (with the ADD.B Dn,-(An) non-collision confirmation), and the CCR
  formula rationale.
- `src/machine/am_cpu.c` — adds 12 new handlers, placed immediately
  after NEGX's own memory-form handlers and before SWAP; 12 new
  `k_opcode_table` rows; entry-count doc comment bumped 1039 → 1051.
- `tests/machine/test_cpu_addx_subx.c` — **NEW FILE**, 62 checks
  across 26 test functions, bundling both mnemonics following
  `test_cpu_bsr_rts.c`'s own bundled-pair structure.
- `CMakeLists.txt` — **one new executable** (`test_cpu_addx_subx`) —
  added to `add_executable`, `target_link_libraries`, `add_test`, and
  the `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists; one
  echo string reworded to avoid a shell-escaping issue from literal
  parentheses.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0292 test file are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
