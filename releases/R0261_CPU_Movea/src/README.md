# R0261 — Source Contribution

R0261 extends one existing module, adds one new test file/executable,
and updates one pre-existing test file at the repository root:

- `include/aminds/am_cpu.h` — adds 24
  `AM_CPU_OPCODE_MOVEA_{W,L}_{DN,AN,AI,PI,PD,DI,IX,AW,AL,PCDI,PCIX,
  IMM}_MASK`/`MATCH` constant pairs (reusing MOVE's own size-field and
  source-addressing-mode encoding verbatim, distinguished only by
  destination-mode field `001`) and one consolidated doc comment
  covering the encoding derivation, the CCR/sign-extension findings,
  and the 21-tests-updated rationale.
- `src/machine/am_cpu.c` — adds 24 new private handlers
  (`handle_movea_{w,l}_{dn,an,ai,pi,pd,di,ix,aw,al,pcdi,pcix,imm}`),
  each reusing its own MOVE sibling's addressing computation verbatim,
  writing the result into An via `write_address_register` (correctly
  resolving the A7/USP-SSP alias) instead of `cpu->d[reg_dst]`, with
  word-form sign-extension into the full 32-bit register and NO CCR
  flag writes of any kind; 24 new `k_opcode_table` rows.
- `tests/machine/test_cpu_movea.c` — **NEW FILE**.
- `tests/machine/test_cpu_move.c` — **21 tests UPDATED IN PLACE**
  (via a precise, individually-verified programmatic transformation,
  not a blanket find-and-replace), reflecting MOVEA's own now-real
  effect where a rejection was previously, correctly, asserted.
- `CMakeLists.txt` — one new executable (`add_executable`/
  `target_link_libraries`/`add_test` for `test_cpu_movea`), plus the
  `verify` target's own `COMMAND`/`COMMENT`/`DEPENDS` wiring updated.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0261 test file OTHER than
`test_cpu_move.c` are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
