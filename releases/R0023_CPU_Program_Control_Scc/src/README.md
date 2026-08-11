# R0023 — Source Contribution

R0023 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds sixteen
  `AM_CPU_OPCODE_S<cc>_MASK`/`MATCH` constant pairs, one new private
  shared helper (`resolve_scc`, the set-byte computation all sixteen
  conditions share), sixteen new private handlers (`handle_st` through
  `handle_sle`, each supplying only its own one-line condition test),
  and sixteen new rows in the existing opcode dispatch table. See
  `../specs/scc_semantics.md` for the full account of the `MASK`
  derivation, including the two wrong values tried before the correct
  one (`0xFFF8`) was found.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release - Scc
touches no Memory at all.

No DBcc (deliberately deferred - see `../specs/scc_semantics.md`), no
full-EA form of Scc, no other memory-addressing-mode form of anything,
and no Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
