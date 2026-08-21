# R0266 — Source Contribution

R0266 extends one existing module and adds five new test files/
executables at the repository root; no pre-existing test file is
modified:

- `include/aminds/am_cpu.h` — adds 15
  `AM_CPU_OPCODE_{ADDI,SUBI,ANDI,ORI,EORI}_{B,W,L}_DN_MASK`/`MATCH`
  constant pairs (filling out the immediate-group opcode nibble
  R0265's own CMPI first opened) and one consolidated doc comment
  covering the top-byte derivation, both CCR formula groups, the
  single-sided write-back reduction, and the EORI-is-genuinely-new
  finding.
- `src/machine/am_cpu.c` — adds 15 new private handlers
  (`handle_{addi,subi,andi,ori,eori}_{b,w,l}_dn`), each reusing
  `handle_cmpi_{b,w,l}_dn`'s own immediate-fetch idiom combined with
  its own mnemonic's already-proven Dn,Dn register-form CCR formula
  and write-back; 15 new `k_opcode_table` rows.
- `tests/machine/test_cpu_addi.c` — **NEW FILE**, 13 tests.
- `tests/machine/test_cpu_subi.c` — **NEW FILE**, 13 tests.
- `tests/machine/test_cpu_andi.c` — **NEW FILE**, 13 tests.
- `tests/machine/test_cpu_ori.c` — **NEW FILE**, 13 tests.
- `tests/machine/test_cpu_eori.c` — **NEW FILE**, 14 tests (includes
  the dedicated genuinely-new-capability test).
- `CMakeLists.txt` — five new executables (`add_executable`/
  `target_link_libraries`/`add_test` for all five), plus the `verify`
  target's own `COMMAND`/`COMMENT`/`DEPENDS` wiring updated.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0266 test file are **not**
modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
