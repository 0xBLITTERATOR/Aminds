# R0288 — Source Contribution

R0288 extends one existing module and adds one new test file — no new
ADR:

- `include/aminds/am_cpu.h` — adds 14 opcode constant pairs
  (`AM_CPU_OPCODE_{JSR,JMP}_{AI,DI,IX,AW,AL,PCDI,PCIX}_MASK`/`MATCH`)
  with a doc comment covering the encoding derivation (cross-checked
  against PEA's own already-frozen constants), the JMP pc-replacement
  mechanism (combining LEA's own `<ea>` ladder with the branch
  handlers' own "assign pc directly" shape), and the JSR push
  mechanism (the ordinary current-mode A7 alias, explicitly NOT the
  exception primitive's own explicit-ssp targeting, with the
  correctness distinction stated).
- `src/machine/am_cpu.c` — adds 14 new handlers
  (`handle_jmp_{ai,di,ix,aw,al,pcdi,pcix}`,
  `handle_jsr_{ai,di,ix,aw,al,pcdi,pcix}`), placed immediately after
  `handle_pea_pcix`; each JMP handler is its own same-suffixed
  `handle_lea_*` counterpart with the destination-register write
  removed and pc set directly; each JSR handler is its own same-
  suffixed `handle_pea_*` counterpart with the pushed value changed
  to the correct per-form return address; 14 new `k_opcode_table`
  rows; entry-count doc comment bumped 975 → 989.
- `tests/machine/test_cpu_jmp_jsr.c` — **NEW FILE**, 51 checks across
  23 test functions, following `test_cpu_bsr_rts.c`'s own bundled-pair
  structure including a JSR-then-RTS round-trip test. Two authoring-
  time test-data bugs (an out-of-range `ssp` value, and a subroutine
  target address exactly at Memory's own 1024-byte boundary that the
  round-trip test genuinely dereferenced) were caught by the first
  test run and corrected — no production-code rework was needed.
- `CMakeLists.txt` — **one new executable** (`test_cpu_jmp_jsr`) —
  added to `add_executable`, `target_link_libraries`, `add_test`, and
  the `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0288 test file are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
