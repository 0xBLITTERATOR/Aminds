# R0254 — Source Contribution

R0254 extends one existing module and four existing test files at the
repository root — no new build targets:

- `include/aminds/am_cpu.h` — adds 24
  `AM_CPU_OPCODE_{BTST,BCHG,BCLR,BSET}_{PI,PD,DI,IX,AW,AL}_MASK`/
  `MATCH` constant pairs (each mnemonic's own Dn-form MATCH with the
  submode's own mode-field offset ORed in, reusing ADDQ.B's own
  R0230-R0240 mode-field values and MASK shapes verbatim) and one
  consolidated doc comment covering the encoding derivation and the
  addressing-computation reuse.
- `src/machine/am_cpu.c` — adds 24 new private handlers (6 submodes ×
  4 mnemonics), each copying its own addressing computation and
  read/write sequencing verbatim from the corresponding ADDQ.B handler
  (R0230-R0240), substituting the bit-test-and-modify computation
  (modulo 8, reusing R0253's own `set_z_flag_from_tested_bit` and bit-
  mask logic) for the arithmetic one; 24 new `k_opcode_table` rows.
- `tests/machine/test_cpu_btst.c` — **extended in place**.
- `tests/machine/test_cpu_bchg.c` — **extended in place**.
- `tests/machine/test_cpu_bclr.c` — **extended in place**.
- `tests/machine/test_cpu_bset.c` — **extended in place**.
- `CMakeLists.txt` — no new executables; only the `verify` target's
  own descriptive echo strings updated, worded from the outset to
  avoid special shell characters.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
