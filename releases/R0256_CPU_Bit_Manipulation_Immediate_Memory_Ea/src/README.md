# R0256 — Source Contribution

R0256 extends one existing module and four existing test files at the
repository root — no new build targets:

- `include/aminds/am_cpu.h` — adds 24
  `AM_CPU_OPCODE_{BTST,BCHG,BCLR,BSET}_IMM_{PI,PD,DI,IX,AW,AL}_MASK`/
  `MATCH` constant pairs (reusing R0254's own mode-field offsets
  applied to the immediate form's own Dn-base MATCH values) and one
  consolidated doc comment covering the encoding derivation and the
  now-genuinely-exercised two-extension-word ordering.
- `src/machine/am_cpu.c` — adds 24 new private handlers (6 submodes ×
  4 mnemonics), each reading the bit-number extension word at
  `pc + 2` FIRST, then the addressing-mode's own extension word(s)
  starting at `pc + 4`, before computing the destination address and
  performing the bit-test-and-modify operation; 24 new
  `k_opcode_table` rows.
- `tests/machine/test_cpu_btst.c` — **extended in place**.
- `tests/machine/test_cpu_bchg.c` — **extended in place**.
- `tests/machine/test_cpu_bclr.c` — **extended in place**.
- `tests/machine/test_cpu_bset.c` — **extended in place**.
- `CMakeLists.txt` — no new executables; only the `verify` target's
  own `COMMENT` acceptance-range wording updated.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
