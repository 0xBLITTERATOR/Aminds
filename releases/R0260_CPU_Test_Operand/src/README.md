# R0260 — Source Contribution

R0260 extends one existing module and adds one new test file/executable
at the repository root:

- `include/aminds/am_cpu.h` — adds 3
  `AM_CPU_OPCODE_TST_{B,W,L}_MASK`/`MATCH` constant pairs (a new
  opcode line, `0x4Axx`, following CLR's/NOT's own established
  size-field arithmetic) and one consolidated doc comment covering the
  encoding derivation, the "why all three sizes at once" scoping
  rationale, and the TAS-adjacency non-collision argument.
- `src/machine/am_cpu.c` — adds 3 new private handlers (`handle_tst_b`,
  `handle_tst_w`, `handle_tst_l`), each reading its own destination's
  size-appropriate slice, setting N/Z via `set_nz_flags` with the
  established sign-extension idiom, clearing V/C, and advancing `pc`
  by 2 — none of them writes to `cpu->d[reg]` at all, TST's own
  defining characteristic; 3 new `k_opcode_table` rows.
- `tests/machine/test_cpu_tst.c` — **NEW FILE**.
- `CMakeLists.txt` — one new executable (`add_executable`/
  `target_link_libraries`/`add_test` for `test_cpu_tst`), plus the
  `verify` target's own `COMMAND`/`COMMENT`/`DEPENDS` wiring updated.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0260 test file are **not**
modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
