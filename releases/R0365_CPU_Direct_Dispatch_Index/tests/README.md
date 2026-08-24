# R0365 — Test Strategy

New suite `tests/machine/test_cpu_dispatch_index.c` — 5 functions, 20
checks, written and run GREEN against the unchanged linear-scan
dispatcher before any implementation existed:

1. **Full-opcode-space identity.** All 65,536 opcodes against a
   verbatim transcription of the pre-change dispatcher reading
   `k_opcode_table` only — ADR-0014 Decision 4's independent second
   record. Compares status, every byte of `am_cpu_t`, and every byte of
   chip, ROM and slow. Explicitly includes `0x23FA` (the table's only
   `publishes_timing == 0` row, so the only opcode exercising the
   UNAVAILABLE write), an odd-`pc` Address Error including its Group-0
   frame, and an uncovered opcode with the CPU bit-for-bit untouched.
2. **Structural facts by two independent methods:** 44,944 covered
   opcodes both by the naive `(op & mask) == match` double loop
   (91,356,224 tests) and by the builder's subset enumeration; 20,592
   uncovered; 0 collisions; 0 rows with `match` outside `mask`.
3. **Disjointness and the match-outside-mask guard**, owned by this
   release; `test_cpu_move_matrix.c`'s source-parsing assertion remains
   as deliberate double entry.

`timed68k` gained the R0362 guest's step-count and colour-clock
identity assertion. `tests/bench/bench_dispatch_cost.c` is committed
with its iteration counts so the ADR's cost model can be re-run; it is
a build target but is not in `verify`.

Gate 4, verified independently: Debug `verify` 25,356/0; Release
`ctest` 120/120; zero warnings in both; `k_opcode_table` byte-identical
to `HEAD`.
