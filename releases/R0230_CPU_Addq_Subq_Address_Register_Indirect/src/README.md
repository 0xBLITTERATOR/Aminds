# R0230 — Source Contribution

R0230 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` — adds the
  `AM_CPU_OPCODE_ADDQ_L_AI_MASK`/`MATCH` and
  `AM_CPU_OPCODE_SUBQ_L_AI_MASK`/`MATCH` constants and doc comment
  (`MASK = 0xF1F8`, mode field fixed at `010`).
- `src/machine/am_cpu.c` — adds `handle_addq_l_ai`, `handle_subq_l_ai`
  (two new private handlers, reusing `handle_add_l_dn_dn`'s/
  `handle_sub_l_dn_dn`'s own R0010/R0011 full-CCR formula and
  `read_address_register` for A7/usp/ssp aliasing); two new
  `k_opcode_table` rows; entry-count comment updated to "three hundred
  and ninety-seven entries".

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and `CMakeLists.txt` are **not** modified by
this Release — no new build target (extends the existing
`test_cpu_addq`/`test_cpu_subq` executables).

No byte/word form at this mechanism, no other addressing-mode
mechanism, and no Raspberry Pi-specific code is introduced — see the
Release Document, Section 4 ("Excluded").
