# R0278 — Source Contribution

R0278 extends one existing module and updates two pre-existing test
files at the repository root; no new files or executables:

- `include/aminds/am_cpu.h` — adds 14
  `AM_CPU_OPCODE_{ROXL,ROXR}_W_{AI,PI,PD,DI,IX,AW,AL}_MASK`/`MATCH`
  constant pairs (reusing R0275's own already-derived opcode
  sub-format and MOVEA's own mode-field offset ladder verbatim,
  applied to each mnemonic's own base) and one consolidated doc
  comment covering the derivation and the dual input/output X
  rationale, plus a note marking the closure of the entire
  eight-mnemonic Shift/Rotate memory-form family.
- `src/machine/am_cpu.c` — adds 14 new private handlers
  (`handle_{roxl,roxr}_w_{ai,pi,pd,di,ix,aw,al}`), each reading the
  destination, consuming the OLD X value as an input to the rotate-
  through-extend, writing the result back to the SAME address, and
  freshly computing NEW X = C as an output, with ROXL's/ROXR's own
  already-proven CCR formula; 14 new `k_opcode_table` rows.
- `tests/machine/test_cpu_roxl.c` and `test_cpu_roxr.c` — **15 new
  tests EXTENDED IN PLACE each**, in their own clearly-separated
  addressing-mode sections.
- `CMakeLists.txt` — **no new executables** (`test_cpu_roxl`/
  `test_cpu_roxr` each extended in place) — only the `verify` target's
  own `COMMENT`/echo wording updated.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0278 test file OTHER than
`test_cpu_roxl.c`/`test_cpu_roxr.c` are **not** modified by this
Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").

This Release closes the entire eight-mnemonic (ASL/ASR/LSL/LSR/ROL/
ROR/ROXL/ROXR) Shift/Rotate memory-form effort first opened at
R0275.
