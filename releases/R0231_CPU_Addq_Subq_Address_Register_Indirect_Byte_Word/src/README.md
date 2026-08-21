# R0231 — Source Contribution

R0231 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` — adds the
  `AM_CPU_OPCODE_ADDQ_B_AI_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADDQ_W_AI_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUBQ_B_AI_MASK`/`MATCH`, and
  `AM_CPU_OPCODE_SUBQ_W_AI_MASK`/`MATCH` constants and doc comment
  (`MASK = 0xF1F8` at both sizes, mode field fixed at `010`).
- `src/machine/am_cpu.c` — adds `handle_addq_b_ai`, `handle_addq_w_ai`,
  `handle_subq_b_ai`, `handle_subq_w_ai` (four new private handlers,
  reusing `handle_add_b_dn_dn`'s/`handle_add_w_dn_dn`'s own R0013 and
  `handle_sub_b_dn_dn`'s/`handle_sub_w_dn_dn`'s own R0014
  partial-width idioms, plus `read_address_register` for A7/usp/ssp
  aliasing); four new `k_opcode_table` rows; entry-count comment
  updated to "four hundred and one entries".

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and `CMakeLists.txt` are **not** modified by
this Release — no new build target (extends the existing
`test_cpu_addq`/`test_cpu_subq` executables).

No other addressing-mode mechanism and no Raspberry Pi-specific code
is introduced — see the Release Document, Section 4 ("Excluded").
