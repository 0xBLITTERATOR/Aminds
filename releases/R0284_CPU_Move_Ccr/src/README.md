# R0284 — Source Contribution

R0284 extends one existing module and adds one new test file — no new
ADR, no new privilege machinery:

- `include/aminds/am_cpu.h` — adds 12 opcode constant pairs
  (`AM_CPU_OPCODE_MOVE_CCR_{DN,AN,AI,PI,PD,DI,IX,AW,AL,PCDI,PCIX,IMM}_
  MASK`/`MATCH`) with a doc comment covering the encoding derivation
  (cross-checked bit-for-bit against MOVEA_W's own already-frozen
  constants), the "replace not combine" semantic, and the copy-
  adaptation-from-MOVEA rationale.
- `src/machine/am_cpu.c` — adds 12 new handlers
  (`handle_move_ccr_{dn,an,ai,pi,pd,di,ix,aw,al,pcdi,pcix,imm}`),
  placed immediately after `handle_move_usp_an`, each a direct copy-
  adaptation of its own same-suffixed `handle_movea_w_*` counterpart
  with the destination-register decode replaced by a fixed low-byte-
  into-sr write and the sign-extension step removed; 12 new
  `k_opcode_table` rows; entry-count doc comment bumped 940 → 952.
- `tests/machine/test_cpu_move_ccr.c` — **NEW FILE**, 36 checks
  across 18 test functions, following `test_cpu_movea.c`'s own "full
  battery on AI, one basic test each for the remaining eleven forms"
  convention.
- `CMakeLists.txt` — **one new executable** (`test_cpu_move_ccr`) —
  added to `add_executable`, `target_link_libraries`, `add_test`, and
  the `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists. One
  authoring bug (a literal `<ea>` in an echo string, interpreted by
  the shell as input redirection) caught and fixed on the first
  `verify` build.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every pre-
R0284 test file are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").

This Release is the first of the three-Release plan R0283's own Gate
0 proposed for the remaining `MOVE to/from SR/CCR` forms.
