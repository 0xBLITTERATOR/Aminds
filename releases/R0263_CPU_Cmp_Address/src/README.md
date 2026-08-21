# R0263 — Source Contribution

R0263 extends one existing module, adds one new test file/executable,
and updates two pre-existing test files at the repository root:

- `include/aminds/am_cpu.h` — adds 24
  `AM_CPU_OPCODE_CMPA_{W,L}_{DN,AN,AI,PI,PD,DI,IX,AW,AL,PCDI,PCIX,
  IMM}_MASK`/`MATCH` constant pairs (reusing ADDA's/SUBA's own
  size-field and source-addressing-mode encoding verbatim, distinguished
  by CMP's own top nibble and the same opmode values `011`/`111` R0262
  already proved collision-free) and one consolidated doc comment
  covering the encoding derivation, the flags-set/no-writeback
  findings, the full-32-bit-width word-form flag confirmation, and the
  34-tests-updated rationale.
- `src/machine/am_cpu.c` — adds 24 new private handlers
  (`handle_cmpa_{w,l}_{dn,an,ai,pi,pd,di,ix,aw,al,pcdi,pcix,imm}`),
  each reusing its own ADDA sibling's addressing computation verbatim,
  but computing `An - sign_extend(source)` (`.W`) or `An - source`
  (`.L`) purely to derive N/Z/V/C via `handle_cmp_l_dn_dn`'s own
  formula, NEVER writing the result back to An; 24 new
  `k_opcode_table` rows.
- `tests/machine/test_cpu_cmpa.c` — **NEW FILE**.
- `tests/machine/test_cpu_cmp.c` — **12 tests UPDATED IN PLACE**
  (via the same precise, individually-verified programmatic
  transformation R0261/R0262 established), reflecting CMPA's own
  now-real effect where a rejection was previously, correctly,
  asserted.
- `tests/machine/test_cpu_eor.c` — **22 tests UPDATED IN PLACE**, the
  same treatment — discovered only after the first post-fix `verify`
  run still failed (see `specs/validation_strategy.md`'s own
  "Discovery note").
- `CMakeLists.txt` — one new executable (`add_executable`/
  `target_link_libraries`/`add_test` for `test_cpu_cmpa`), plus the
  `verify` target's own `COMMAND`/`COMMENT`/`DEPENDS` wiring updated.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0263 test file OTHER than
`test_cpu_cmp.c`/`test_cpu_eor.c` are **not** modified by this
Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
