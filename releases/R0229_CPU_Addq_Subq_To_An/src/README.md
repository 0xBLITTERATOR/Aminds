# R0229 — Source Contribution

R0229 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` — adds the
  `AM_CPU_OPCODE_ADDQ_W_AN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_ADDQ_L_AN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_SUBQ_W_AN_MASK`/`MATCH`, and
  `AM_CPU_OPCODE_SUBQ_L_AN_MASK`/`MATCH` constants and doc comment
  (`MASK = 0xF1F8`, the mode field fixed at `001` instead of `000`).
- `src/machine/am_cpu.c` — adds `handle_addq_w_an`, `handle_addq_l_an`,
  `handle_subq_w_an`, `handle_subq_l_an` (four new private handlers,
  reusing `read_address_register`/`write_address_register` for correct
  A7/usp/ssp aliasing, writing NO flag bits at all); four new
  `k_opcode_table` rows; entry-count comment updated to "three hundred
  and ninety-five entries".

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and `CMakeLists.txt` are **not** modified by
this Release — ADDQ/SUBQ `#<data>,An` touches no memory and introduces
no new build target (extends the existing `test_cpu_addq`/
`test_cpu_subq` executables).

No memory-addressing form, no MOVEA/ADDA/SUBA, no byte-width An
destination, and no Raspberry Pi-specific code is introduced — see the
Release Document, Section 4 ("Excluded").
