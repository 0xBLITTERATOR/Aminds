# R0255 — Source Contribution

R0255 extends one existing module and four existing test files at the
repository root — no new build targets:

- `include/aminds/am_cpu.h` — adds four
  `AM_CPU_OPCODE_{BTST,BCHG,BCLR,BSET}_IMM_AI_MASK`/`MATCH` constant
  pairs (`MASK = 0xFFF8`, `MATCH` each mnemonic's own Dn-immediate-
  form MATCH with the AI mode field ORed in) and one consolidated doc
  comment covering the encoding derivation, the two-extension-word
  ordering (and its own AI-specific limitation), and the two
  independent failure classes.
- `src/machine/am_cpu.c` — adds four new private handlers
  (`handle_btst_imm_ai`, `handle_bchg_imm_ai`, `handle_bclr_imm_ai`,
  `handle_bset_imm_ai`), each reading the bit-number extension word
  BEFORE computing the destination address via `read_address_
  register`, re-deriving the sequencing from Musashi's own `,8,s`
  reference handlers; four new `k_opcode_table` rows.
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
