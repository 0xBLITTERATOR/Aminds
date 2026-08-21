# R0257 — Source Contribution

R0257 extends one existing module and one existing test file at the
repository root — no new build targets:

- `include/aminds/am_cpu.h` — adds 4
  `AM_CPU_OPCODE_BTST_{PCDI,PCIX}_MASK`/`MATCH` and
  `AM_CPU_OPCODE_BTST_IMM_{PCDI,PCIX}_MASK`/`MATCH` constant pairs and
  one consolidated doc comment covering the encoding derivation, the
  BTST-only scope rationale, and the register-vs-immediate
  pc-advancement/base-address divergence.
- `src/machine/am_cpu.c` — adds 4 new private handlers
  (`handle_btst_pcdi`, `handle_btst_pcix`, `handle_btst_imm_pcdi`,
  `handle_btst_imm_pcix`), each computing a PC-relative destination
  address via LEA's/PEA's own base-address formula (`base = cpu->pc +
  2u` for the register form, `base = cpu->pc + 4u` for the immediate
  form, to account for its own leading bit-number extension word)
  before performing the bit-test operation; 4 new `k_opcode_table`
  rows.
- `tests/machine/test_cpu_btst.c` — **extended in place**.
- `CMakeLists.txt` — no new executables; only the `verify` target's
  own `COMMENT` acceptance-range wording updated.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and
`tests/machine/test_cpu_bchg.c`/`test_cpu_bclr.c`/`test_cpu_bset.c`
are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
