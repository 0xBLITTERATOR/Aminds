# R0244 — Source Contribution

R0244 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` — adds four
  `AM_CPU_OPCODE_{BTST,BCHG,BCLR,BSET}_IMM_DN_MASK`/`MATCH` constant
  pairs and one consolidated doc comment (`MASK = 0xFFF8`).
- `src/machine/am_cpu.c` — adds four new private handlers
  (`handle_btst_imm_dn`, `handle_bchg_imm_dn`, `handle_bclr_imm_dn`,
  `handle_bset_imm_dn`), each reusing `set_z_flag_from_tested_bit`
  (from R0243) unchanged; four new `k_opcode_table` rows; entry-count
  comment updated to "four hundred and fifty-nine entries".
- `tests/machine/test_cpu_btst.c`/`test_cpu_bchg.c`/
  `test_cpu_bclr.c`/`test_cpu_bset.c` — each extended in place with a
  new immediate-form test section and updated `main()`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and `CMakeLists.txt` are **not** modified by
this Release — no new build target (extends the four executables
R0243 created).

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
