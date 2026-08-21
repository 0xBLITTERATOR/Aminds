# R0253 — Source Contribution

R0253 extends one existing module and four existing test files at the
repository root — no new build targets:

- `include/aminds/am_cpu.h` — adds four
  `AM_CPU_OPCODE_{BTST,BCHG,BCLR,BSET}_AI_MASK`/`MATCH` constant pairs
  (`MASK = 0xF1F8`, `MATCH` each mnemonic's own Dn-form MATCH with the
  mode field changed from `000` to `010`) and one consolidated doc
  comment covering the encoding derivation, the modulo-8 bit-number
  formula, and the two genuinely new failure classes (BTST's own first
  fallible operation; BCHG's/BCLR's/BSET's own genuine read-modify-
  write).
- `src/machine/am_cpu.c` — adds four new private handlers
  (`handle_btst_ai`, `handle_bchg_ai`, `handle_bclr_ai`,
  `handle_bset_ai`), each reusing `read_address_register` (for the
  destination address), `am_memory_read8`/`am_memory_write8` (for the
  destination byte, reusing `handle_addq_b_ai`'s own R0230
  read-modify-write idiom), and `set_z_flag_from_tested_bit`
  (unchanged since R0243); four new `k_opcode_table` rows.
- `tests/machine/test_cpu_btst.c` — **extended in place**.
- `tests/machine/test_cpu_bchg.c` — **extended in place**.
- `tests/machine/test_cpu_bclr.c` — **extended in place**.
- `tests/machine/test_cpu_bset.c` — **extended in place**.
- `CMakeLists.txt` — no new executables; only the `verify` target's
  own descriptive echo strings updated (reworded to avoid literal
  parentheses, which the shell misinterprets).

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
