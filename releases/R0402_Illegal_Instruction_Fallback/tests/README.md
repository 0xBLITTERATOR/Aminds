# R0402 — Tests

The largest test change in the campaign, and most of it is migration.

**Instruments repaired** (Gate 2 conditions 1-4, the ones its verdict
turned on): `am68k_vectors.c` and `mcl68_run.c` gain decode-gap
detectors; `test_cpu_move_matrix.c`'s parse-faithfulness check is
re-expressed. All three use one mechanism - seed vector 4, test where
the PC landed.

**One test deleted**, on R0387's own written instruction, its subject
having ceased to exist. **One test restructured, NOT deleted**: Gate 2
showed its subject was ADR-0015 Decision 6, not an undecoded opcode.

**36 assertions migrated** across 16 files. Most became sharper: "it
returns an error" was negative, "it took vector 4 and no register
moved" is positive - and is what those tests were always for.
