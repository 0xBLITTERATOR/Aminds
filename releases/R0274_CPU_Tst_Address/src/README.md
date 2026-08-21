# R0274 — Source Contribution

R0274 extends one existing module and updates one pre-existing test
file at the repository root; no new files or executables:

- `include/aminds/am_cpu.h` — adds 21
  `AM_CPU_OPCODE_TST_{B,W,L}_{AI,PI,PD,DI,IX,AW,AL}_MASK`/`MATCH`
  constant pairs (reusing MOVEA's own mode-field offset ladder
  verbatim, applied to TST's own Dn-form base match values) and one
  consolidated doc comment covering the encoding derivation, the
  read-only mechanics, the TAS-non-collision proof, and the
  re-verification of the pre-existing An-direct rejection test's own
  continued correctness.
- `src/machine/am_cpu.c` — adds 21 new private handlers
  (`handle_tst_{b,w,l}_{ai,pi,pd,di,ix,aw,al}`), each reading the
  destination and setting N/Z, with V/C unconditionally cleared and X
  untouched, never writing back; 21 new `k_opcode_table` rows.
- `tests/machine/test_cpu_tst.c` — **20 new tests EXTENDED IN
  PLACE**, in their own clearly-separated addressing-mode section.
- `CMakeLists.txt` — **no new executables** (`test_cpu_tst` extended
  in place) — only the `verify` target's own `COMMENT`/echo wording
  updated.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0274 test file OTHER than
`test_cpu_tst.c` are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
