# R0245 — Source Contribution

R0245 extends one existing module and adds two new test executables
at the repository root:

- `include/aminds/am_cpu.h` — adds two
  `AM_CPU_OPCODE_{ASL,ASR}_L_DN_MASK`/`MATCH` constant pairs (`MASK =
  0xF1F8`, `MATCH` holding the quick-count field wildcarded to `0`)
  and one consolidated doc comment covering the encoding derivation,
  the Musashi cross-check, and the MATCH-constant bug fixed during
  Gate 4.
- `src/machine/am_cpu.c` — adds two new private handlers
  (`handle_asl_l_dn`, `handle_asr_l_dn`), each re-deriving its own CCR
  formula from Musashi's own reference handlers; two new
  `k_opcode_table` rows; entry-count comment updated to "four hundred
  and sixty-one entries".
- `tests/machine/test_cpu_asl.c` — **new file**.
- `tests/machine/test_cpu_asr.c` — **new file**.
- `CMakeLists.txt` — two new executable targets, two new `add_test`
  entries, new `verify` target wiring.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
