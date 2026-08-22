# R0306 — Source Contribution

R0306 extends two existing modules and adds one new test file — no
new ADR:

- `include/aminds/am_cpu.h` — adds 8 opcode constant pairs
  (`AM_CPU_OPCODE_MOVEM_W_ER_AI_MASK`/`MATCH` through
  `AM_CPU_OPCODE_MOVEM_W_ER_PCIX_MASK`/`MATCH`), inserted immediately
  after R0305's own DIVS.W IMM block and before SBCD's own block,
  with a doc comment covering the full encoding derivation (including
  the Musashi cross-check and the discarded incorrect earlier guess),
  the register-list bit-order/sign-extension semantics, the two-
  extension-word ordering, and the disclosed non-atomic failure
  policy.
- `src/machine/am_cpu.c` — adds 2 new file-local shared helpers
  (`movem_w_write_register`, `movem_w_er_transfer`) and 8 new
  handlers (`handle_movem_w_er_ai` through `handle_movem_w_er_pcix`),
  placed immediately after `handle_divs_w_imm`; 8 new
  `k_opcode_table` rows; entry-count doc comment bumped 1133 → 1141.
- `tests/machine/test_cpu_movem.c` — **NEW FILE**, 40 checks across
  16 test functions.
- `CMakeLists.txt` — **one new executable** (`test_cpu_movem`) —
  added to `add_executable`, `target_link_libraries`, `add_test`, and
  the `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists,
  corrected once for a shell-quoting bug (see the Release Document,
  Section 2).

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every
pre-R0306 test file are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
