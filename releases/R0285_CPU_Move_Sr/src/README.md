# R0285 — Source Contribution

R0285 extends one existing module and adds one new test file — no new
ADR:

- `include/aminds/am_cpu.h` — adds 12 opcode constant pairs
  (`AM_CPU_OPCODE_MOVE_SR_{DN,AN,AI,PI,PD,DI,IX,AW,AL,PCDI,PCIX,IMM}_
  MASK`/`MATCH`) with a doc comment covering the encoding derivation
  (cross-checked against both R0284's own already-frozen constants
  and this codebase's own independent R0264 doc-comment note), the
  privilege-check integration, and the full-16-bit-write semantic
  difference from `MOVE <ea>,CCR` including the self-demotion
  consequence.
- `src/machine/am_cpu.c` — adds 12 new handlers
  (`handle_move_sr_{dn,an,ai,pi,pd,di,ix,aw,al,pcdi,pcix,imm}`),
  placed immediately after `handle_move_ccr_imm`, each a direct
  copy-adaptation of its own same-suffixed `handle_move_ccr_*`
  counterpart with the privilege check prepended and the low-byte-
  into-sr write replaced by a full-word replace; 12 new
  `k_opcode_table` rows; entry-count doc comment bumped 952 → 964.
- `tests/machine/test_cpu_move_sr.c` — **NEW FILE**, 40 checks across
  18 test functions, following `test_cpu_move_ccr.c`'s own structure
  plus dedicated privilege-violation and self-demotion tests.
- `CMakeLists.txt` — **one new executable** (`test_cpu_move_sr`) —
  added to `add_executable`, `target_link_libraries`, `add_test`, and
  the `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists,
  using plain "ea" (not `<ea>`) in the new echo string per R0284's own
  shell-escaping lesson.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every pre-
R0285 test file are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").

This Release is the second of the three-Release plan R0283's own Gate
0 proposed for the remaining `MOVE to/from SR/CCR` forms.
