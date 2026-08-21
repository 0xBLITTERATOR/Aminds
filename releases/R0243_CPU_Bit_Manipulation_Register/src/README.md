# R0243 — Source Contribution

R0243 extends one existing module and adds four new test executables
at the repository root:

- `include/aminds/am_cpu.h` — adds four
  `AM_CPU_OPCODE_{BTST,BCHG,BCLR,BSET}_DN_DN_MASK`/`MATCH` constant
  pairs and one consolidated doc comment (`MASK = 0xF1F8`).
- `src/machine/am_cpu.c` — adds a new `set_z_flag_from_tested_bit`
  helper (placed immediately after `set_nz_flags`); adds four new
  private handlers (`handle_btst_dn_dn`, `handle_bchg_dn_dn`,
  `handle_bclr_dn_dn`, `handle_bset_dn_dn`); four new
  `k_opcode_table` rows; entry-count comment updated to "four hundred
  and fifty-five entries".
- `tests/machine/test_cpu_btst.c` — **new file**.
- `tests/machine/test_cpu_bchg.c` — **new file**.
- `tests/machine/test_cpu_bclr.c` — **new file**.
- `tests/machine/test_cpu_bset.c` — **new file**.
- `CMakeLists.txt` — four new executable targets, four new `add_test`
  entries, new `verify` target wiring.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
