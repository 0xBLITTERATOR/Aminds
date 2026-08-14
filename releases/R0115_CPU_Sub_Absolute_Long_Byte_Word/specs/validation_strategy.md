# Validation Strategy — R0115

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 28 new test
functions (14 per size, 50 new checks, 1813 total in the suite),
covering per size:

- basic difference value correctness, using the address given
  directly by the 32-bit address word;
- narrow-width correctness: destination's own upper bits preserved;
- full isolation confirming A registers/usp/ssp are completely
  untouched — no register operand at all;
- N/Z boundary conditions;
- a representative V/C (borrow/overflow) boundary case;
- X mirrors C on the set path;
- system byte unaffected;
- both fallible reads (address word, effective address) tested
  independently;
- non-collision against SUB.L (xxx).L,Dn (R0113, the same ea-mode/
  sub-mode at a different opmode), SUB.L (xxx).W,Dn (R0109, the same
  opmode at a different sub-mode), and SUB.B/W (An),Dn (R0089, the
  same opmode at a different ea-mode);
- determinism across independently-executed instances.

All 28 tests passed on the first full build/test run — zero
test-authoring bugs.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
