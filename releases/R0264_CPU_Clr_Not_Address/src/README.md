# R0264 — Source Contribution

R0264 extends one existing module and updates two pre-existing test
files at the repository root; no new files or executables:

- `include/aminds/am_cpu.h` — adds 42
  `AM_CPU_OPCODE_{CLR,NOT}_{B,W,L}_{AI,PI,PD,DI,IX,AW,AL}_MASK`/
  `MATCH` constant pairs (reusing MOVEA's own mode-field offset
  ladder verbatim, applied to CLR's/NOT's own single-operand,
  no-separate-source-register shape) and one consolidated doc comment
  covering the encoding derivation, the CCR findings, the CLR
  read-before-write architectural decision and its own known
  testability limitation, and the zero-regressions collision-check
  result.
- `src/machine/am_cpu.c` — adds 42 new private handlers
  (`handle_{clr,not}_{b,w,l}_{ai,pi,pd,di,ix,aw,al}`), each reusing
  ADD's/SUB's own memory-destination addressing computation verbatim
  with the separate source-register field removed. CLR's own handlers
  perform a discarded read via `am_memory_read{8,16,32}` before
  writing zero via `am_memory_write{8,16,32}`; NOT's own handlers
  perform a genuine read, bitwise-complement, then write. 42 new
  `k_opcode_table` rows.
- `tests/machine/test_cpu_clr.c` — **20 new tests EXTENDED IN
  PLACE**, covering all seven new addressing forms across all three
  sizes with a full battery on the richest form (AI, `.L`) and lighter
  representative coverage elsewhere, per the established
  Bit-Manipulation-family precedent for later addressing forms.
- `tests/machine/test_cpu_not.c` — **20 new tests EXTENDED IN
  PLACE**, the same structure, adapted for NOT's own genuine
  read-modify-write complement.
- `CMakeLists.txt` — **no new executables** (`test_cpu_clr`/
  `test_cpu_not` extended in place) — only the `verify` target's own
  `COMMENT`/echo wording updated.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0264 test file OTHER than
`test_cpu_clr.c`/`test_cpu_not.c` are **not** modified by this
Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
