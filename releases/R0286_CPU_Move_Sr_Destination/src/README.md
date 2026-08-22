# R0286 — Source Contribution

R0286 extends one existing module and one pre-existing test file — no
new files, no new executables, no new ADR:

- `include/aminds/am_cpu.h` — adds 8 opcode constant pairs
  (`AM_CPU_OPCODE_MOVE_SR_DEST_{DN,AI,PI,PD,DI,IX,AW,AL}_MASK`/
  `MATCH`) with a doc comment covering the four-slot family encoding
  derivation, the 8-form destination set and its CLR-precedent
  justification, the unprivileged finding, the no-CCR-effect finding,
  and the full discarded-read-before-write architectural decision
  with its own reasoning recorded explicitly.
- `src/machine/am_cpu.c` — adds 8 new handlers
  (`handle_move_sr_dest_{dn,ai,pi,pd,di,ix,aw,al}`, the `_dest_`
  infix disambiguating from R0285's own source-direction
  `handle_move_sr_{dn,an,ai,...}`), placed immediately after
  `handle_move_sr_imm`; each a clean-write copy-adaptation of its own
  same-suffixed `handle_clr_b_*` counterpart with the discarded read
  removed and the write value changed from a fixed zero to the full
  `cpu->sr`; 8 new `k_opcode_table` rows; entry-count doc comment
  bumped 964 → 972.
- `tests/machine/test_cpu_move_sr.c` — **extended in place**, 13 new
  tests in a new "MOVE SR,<ea> (destination forms, R0286)" section.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), `CMakeLists.txt`
(no new executables), and every other pre-R0286 test file are **not**
modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").

**This Release closes the entire five-form `MOVE to/from SR/CCR/USP`
family** first opened at R0283.
