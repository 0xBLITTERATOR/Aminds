# R0249 — Source Contribution

R0249 extends one existing module and two existing test files at the
repository root — no new build targets:

- `include/aminds/am_cpu.h` — adds two
  `AM_CPU_OPCODE_{ASL,ASR}_L_DN_R_MASK`/`MATCH` constant pairs (`MASK
  = 0xF1F8`, `MATCH` each mnemonic's own quick-form MATCH with bit 5
  set) and one consolidated doc comment covering the encoding
  derivation, the three-way count branch, and the Musashi cross-check
  for each formula.
- `src/machine/am_cpu.c` — adds two new private handlers
  (`handle_asl_l_dn_r`, `handle_asr_l_dn_r`), each re-deriving its own
  three-way-branch CCR formula from Musashi's own `,32,r` reference
  handlers, reading both the count-source and destination registers
  before any write (correctly handling the same-register case); two
  new `k_opcode_table` rows.
- `tests/machine/test_cpu_asl.c` — **extended in place**.
- `tests/machine/test_cpu_asr.c` — **extended in place**.
- `CMakeLists.txt` — no new executables; only the `verify` target's
  own descriptive echo strings updated to mention both quick-count and
  register-count forms.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
