# R0275 — Source Contribution

R0275 extends one existing module and updates two pre-existing test
files at the repository root; no new files or executables:

- `include/aminds/am_cpu.h` — adds 14
  `AM_CPU_OPCODE_{ASL,ASR}_W_{AI,PI,PD,DI,IX,AW,AL}_MASK`/`MATCH`
  constant pairs (reusing MOVEA's own mode-field offset ladder
  verbatim, applied to each mnemonic's own newly-derived memory-form
  base) and one consolidated doc comment covering the full bit-level
  encoding derivation, the read-modify-write mechanics, the CCR
  re-derivation for the fixed `data=1` case, and the adjacency-hazard
  check.
- `src/machine/am_cpu.c` — adds 14 new private handlers
  (`handle_{asl,asr}_w_{ai,pi,pd,di,ix,aw,al}`), each reading the
  destination, shifting it by exactly 1, writing the result back to
  the SAME address, with ASL's/ASR's own already-proven CCR formulas
  narrowed to the fixed-count, word-width case; 14 new
  `k_opcode_table` rows.
- `tests/machine/test_cpu_asl.c` and `test_cpu_asr.c` — **14 new
  tests EXTENDED IN PLACE each**, in their own clearly-separated
  addressing-mode sections.
- `CMakeLists.txt` — **no new executables** (`test_cpu_asl`/
  `test_cpu_asr` each extended in place) — only the `verify` target's
  own `COMMENT`/echo wording updated.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0275 test file OTHER than
`test_cpu_asl.c`/`test_cpu_asr.c` are **not** modified by this
Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
