# R0277 — Source Contribution

R0277 extends one existing module and updates two pre-existing test
files at the repository root; no new files or executables:

- `include/aminds/am_cpu.h` — adds 14
  `AM_CPU_OPCODE_{ROL,ROR}_W_{AI,PI,PD,DI,IX,AW,AL}_MASK`/`MATCH`
  constant pairs (reusing R0275's own already-derived opcode
  sub-format and MOVEA's own mode-field offset ladder verbatim,
  applied to each mnemonic's own base) and one consolidated doc
  comment covering the derivation and the X-omitted-from-clear-mask
  CCR rationale.
- `src/machine/am_cpu.c` — adds 14 new private handlers
  (`handle_{rol,ror}_w_{ai,pi,pd,di,ix,aw,al}`), each reading the
  destination, rotating it by exactly 1, writing the result back to
  the SAME address, with ROL's/ROR's own already-proven
  X-deliberately-untouched CCR formula; 14 new `k_opcode_table` rows.
- `tests/machine/test_cpu_rol.c` and `test_cpu_ror.c` — **14 new
  tests EXTENDED IN PLACE each**, in their own clearly-separated
  addressing-mode sections.
- `CMakeLists.txt` — **no new executables** (`test_cpu_rol`/
  `test_cpu_ror` each extended in place) — only the `verify` target's
  own `COMMENT`/echo wording updated.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0277 test file OTHER than
`test_cpu_rol.c`/`test_cpu_ror.c` are **not** modified by this
Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
