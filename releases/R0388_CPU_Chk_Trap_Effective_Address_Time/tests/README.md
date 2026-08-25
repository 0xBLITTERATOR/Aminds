# R0388 — Tests

Three added, to `test_cpu_timing_miscellaneous.c`'s `test_chk_timing`,
which previously covered all eleven Table 8-12 no-trap cells and the
trapping path **not at all**.

The three span the addend on purpose — `Dn` (40), `(An)` (44),
`(xxx).L` (52). A `Dn`-only trap test would pass against the defect
this release fixes, since Dn's addend is zero; that reasoning is
recorded in the test body so it is not lost, and generalised in
specs/ S-4.

The `Dn` case also asserts `pc == 0x400`, so the test proves a trap was
actually taken rather than asserting a cycle count against an
instruction that quietly did not trap.
