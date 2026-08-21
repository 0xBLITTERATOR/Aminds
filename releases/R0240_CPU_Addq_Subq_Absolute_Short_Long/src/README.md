# R0240 — Source Contribution

R0240 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` — adds twelve
  `AM_CPU_OPCODE_{ADDQ,SUBQ}_{B,W,L}_{AW,AL}_MASK`/`MATCH` constant
  pairs and one consolidated doc comment (`MASK = 0xF1FF` throughout,
  register field fixed rather than wildcarded).
- `src/machine/am_cpu.c` — adds twelve new private handlers
  (`handle_addq_b_aw` through `handle_subq_l_al`), combining
  `handle_eor_l_dn_aw`'s/`handle_eor_l_dn_al`'s own R0221/R0223
  address-computation shape with `handle_addq_l_ai`'s/
  `handle_addq_b_ai`'s/`handle_addq_w_ai`'s own R0230/R0231 CCR
  idioms unchanged; twelve new `k_opcode_table` rows; entry-count
  comment updated to "four hundred and thirty-seven entries".

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and `CMakeLists.txt` are **not** modified by
this Release — no new build target (extends the existing
`test_cpu_addq`/`test_cpu_subq` executables).

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
