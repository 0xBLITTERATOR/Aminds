# R0239 — Source Contribution

R0239 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` — adds the
  `AM_CPU_OPCODE_ADDQ_B_IX_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADDQ_W_IX_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUBQ_B_IX_MASK`/`MATCH`, and
  `AM_CPU_OPCODE_SUBQ_W_IX_MASK`/`MATCH` constants and doc comment
  (`MASK = 0xF1F8`, mode field fixed at `110`, size field `00`/`01`).
- `src/machine/am_cpu.c` — adds `handle_addq_b_ix`, `handle_addq_w_ix`,
  `handle_subq_b_ix`, `handle_subq_w_ix` (four new private handlers,
  combining R0238's own brief-extension-word index-decode shape with
  R0231's own AI byte/word partial-width CCR idiom); four new
  `k_opcode_table` rows; entry-count comment updated to "four hundred
  and twenty-five entries".

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and `CMakeLists.txt` are **not** modified by
this Release — no new build target (extends the existing
`test_cpu_addq`/`test_cpu_subq` executables).

No other addressing-mode mechanism, and no Raspberry Pi-specific code
is introduced — see the Release Document, Section 4 ("Excluded").
