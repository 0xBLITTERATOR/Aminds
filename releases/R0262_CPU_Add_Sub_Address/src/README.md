# R0262 — Source Contribution

R0262 extends one existing module, adds two new test files/
executables, and updates two pre-existing test files at the
repository root:

- `include/aminds/am_cpu.h` — adds 48
  `AM_CPU_OPCODE_{ADDA,SUBA}_{W,L}_{DN,AN,AI,PI,PD,DI,IX,AW,AL,PCDI,
  PCIX,IMM}_MASK`/`MATCH` constant pairs (reusing MOVEA's own
  size-field and source-addressing-mode encoding verbatim, distinguished
  by ADD's/SUB's own top nibble and their own opmode values `011`/
  `111`) and one consolidated doc comment covering the encoding
  derivation, the no-flags/source-sign-extension findings, the
  same-register postincrement ordering resolution, and the
  50-tests-updated rationale.
- `src/machine/am_cpu.c` — adds 48 new private handlers
  (`handle_{adda,suba}_{w,l}_{dn,an,ai,pi,pd,di,ix,aw,al,pcdi,pcix,
  imm}`), each reusing its own MOVEA sibling's addressing computation
  verbatim, but accumulating onto An's own existing value
  (`read_address_register(cpu, reg_dst) +/- sign_extend(source)`)
  instead of overwriting it, writing the result via
  `write_address_register` (correctly resolving the A7/USP-SSP alias),
  with word-form sign-extension applied to the SOURCE operand only and
  NO CCR flag writes of any kind; 48 new `k_opcode_table` rows.
- `tests/machine/test_cpu_adda.c` — **NEW FILE**.
- `tests/machine/test_cpu_suba.c` — **NEW FILE**.
- `tests/machine/test_cpu_add.c` — **25 tests UPDATED IN PLACE**
  (via the same precise, individually-verified programmatic
  transformation R0261 established), reflecting ADDA's own now-real
  effect where a rejection was previously, correctly, asserted.
- `tests/machine/test_cpu_sub.c` — **25 tests UPDATED IN PLACE**, the
  same treatment for SUBA — including the equivalent tests initially
  hidden by the `verify` target's own chained-command early-exit
  behavior (see `specs/validation_strategy.md`'s own "Discovery note").
- `CMakeLists.txt` — two new executables (`add_executable`/
  `target_link_libraries`/`add_test` for `test_cpu_adda` and
  `test_cpu_suba`), plus the `verify` target's own `COMMAND`/
  `COMMENT`/`DEPENDS` wiring updated.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0262 test file OTHER than
`test_cpu_add.c`/`test_cpu_sub.c` are **not** modified by this
Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
