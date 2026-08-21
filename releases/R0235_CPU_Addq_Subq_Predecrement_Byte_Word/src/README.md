# R0235 — Source Contribution

R0235 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` — adds the
  `AM_CPU_OPCODE_ADDQ_B_PD_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADDQ_W_PD_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUBQ_B_PD_MASK`/`MATCH`, and
  `AM_CPU_OPCODE_SUBQ_W_PD_MASK`/`MATCH` constants and doc comment
  (`MASK = 0xF1F8` at both sizes, mode field fixed at `100`).
- `src/machine/am_cpu.c` — adds `handle_addq_b_pd`, `handle_addq_w_pd`,
  `handle_subq_b_pd`, `handle_subq_w_pd` (four new private handlers,
  reusing R0233's own PI byte/word CCR idiom plus
  `predecrement_byte_amount` (R0035) for the A7 byte-width exception);
  four new `k_opcode_table` rows; entry-count comment updated to "four
  hundred and thirteen entries".

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and `CMakeLists.txt` are **not** modified by
this Release — no new build target (extends the existing
`test_cpu_addq`/`test_cpu_subq` executables).

No other addressing-mode mechanism and no Raspberry Pi-specific code
is introduced — see the Release Document, Section 4 ("Excluded").
